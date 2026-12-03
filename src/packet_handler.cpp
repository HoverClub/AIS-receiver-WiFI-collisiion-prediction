/*
 * AIS packet handler for MSP430 + Si4362
 * Author: Adrian Studer
 * License: CC BY-SA Creative Commons Attribution-ShareAlike
 *          https://creativecommons.org/licenses/by-sa/4.0/
 *          Please contact the author if you want to use this work in a closed-source project
 */

//#include <msp430.h>
#include<Arduino.h>
#include <inttypes.h>

#include "defines.h"
#include "radio.h"
#include "fifo.h"
#include "packet_handler.h"
#include "config.h"
#include "nmea.h"

typedef enum {
  BIT_STATE_PREAMBLE_SYNC,
  BIT_STATE_PREFETCH,
  BIT_STATE_IN_PACKET
} BitState;

typedef enum {
  NO_ACTION,
  RESTART_RX,
} Action;

volatile uint8_t ph_last_error = PH_ERROR_NONE;
volatile uint8_t ph_radio_channel = 0;
volatile bool ph_do_hop = false;						// signal main loop to swap channel
uint8_t ph_hop_counter = 0xff; // ## bits to wait for sync+startflag
volatile uint8_t ph_preamble;

// copies of various data used inside int handler (can't use preferences directly!)
volatile uint8_t ph_hop = HOP_A;
volatile bool ph_test = DEFAULT_TEST_MODE;
volatile bool ph_debug = DEFAULT_DEBUG_MODE;
volatile int16_t ph_radio_dbm[2] = {0}; // current dbm values for each radio

uint8_t mBitState[2] = {NO_ACTION, NO_ACTION};    // packet handler state
uint8_t mLastNRZIBit[2];                          // last bit rec'd for NRZI test
uint32_t mbitBuffer[2] = {0,0};                   // look ahead bit buffer
uint16_t mBitCount[2] = {0};                      // recd bit count (incl stuffbits)
uint8_t mOneBitCount[2] = {0};                    // stuff bit coounter
uint16_t rx_crc[2] = {0xffff, 0xffff};            // CRC for current packet
uint32_t preSyncPattern1 = (STARTEND_FLAG << 24) | 0x555500; // up to 24b preamble - defaults to 16b
uint32_t preSyncPattern2 = preSyncPattern1 ^ 0xffff00; // .. inverted preamble bits are also possible
uint32_t preSyncMask = 0xffffff00;
uint8_t one_count[2];

uint16_t ph_max_bit_cnt[2];                       // max # of bits expected for the current msgID type
uint8_t ph_invalid_restart_count[2] = {0, 0};     // consecutive invalid-packet restarts before hopping a single radio
uint16_t msgBitCount[] = {                        // lookup for # of bits expected for each msg type 1-27 (n/incl end flag)
  0,
  168,
  168,
  168,
  168,
  424,
  251,
  168,
  57,
  168,
  72,
  168,
  73,
  73,
  41,
  160,
  144,
  816,
  168,
  312,
  160,
  361,
  168,
  160,
  168,
  40+16+128,
  40+30+16+1004+20,
  96
};

char aisString[(MAX_AIS_DATA_BITS / 6) + 2] = {0};  // ais bitstream converted to 6bit ascii
uint8_t aisBits[(MAX_AIS_DATA_BITS / 8) + 2] = {0}; // ais bitstream

// fifo access
extern volatile uint8_t fifo_buffer[2][FIFO_BUFFER_SIZE];				// buffer to hold packet data
extern volatile FIFO_PTR_TYPE fifo_packets[2][FIFO_PACKETS];			// table with start offsets of received packets
extern volatile uint8_t fifo_packet_in[2];				// table index of incoming packet
extern volatile uint8_t fifo_packet_out[2];							  // table index of outgoing packet

extern Preferences config;
extern bool got2ndRadio;
extern const uint8_t numVessels;
extern vessel_t vessels[];
extern const char * vesselType5[];

void ph_setup_sync() {
  /*
  Setup programmable# of preamble bit count
    
  dAISy checks for 8 valid preamble bits, Maiana for 4.  Tx sends 24 bits BUT the 1st ~5 bits can be sent during
  Tx power ramp up so may be less detectable at distance.

  A short preamble (4-8bit) + start flag bit sequence occurs during noise surprisingly often!  The odds of the
  noise data having valid stuff bits AND passing the crc check is virtually zero.  The main issue with detecting 
  'false' preamble/sync is that the handler would miss a valid preamble/sync while it is reading the data payload 
  (it'l'  fail the stuffbit when reading the start flag).  The entire packet after that would then be discarded. 
  AIS reporting intervals vary with vessel speed but it could be several seconds before the 'discarded' packet is 
  sent again (and, again, noise could cause it to be missed).

  Safest option is probably to check for 16 preamble bits (Tx sends 24) which would give high confidence we have 
  found a valid packet start?
  */
  uint32_t requestedPreamble = config.getUInt("PREAMBLE");
  switch (requestedPreamble) {
    case 4: // 4 bit preamb
      preSyncMask = 0xfff00000; 
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x500000;
      preSyncPattern2 = preSyncPattern1 ^ 0x00f00000; // with inverted preamble pattern
      break;

    case 8: // 8 bit preamb
      preSyncMask = 0xffff0000; 
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x550000;
      preSyncPattern2 = preSyncPattern1 ^ 0x00ff0000; // with inverted preamble pattern
      break;
    
    case 12: // 12 bit preamb
      preSyncMask = 0xfffff000; 
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x555000;
      preSyncPattern2 = preSyncPattern1 ^ 0x00fff000; // with inverted preamble pattern
      break;

    case 16: // 16 bit preamb
      preSyncMask = 0xffffff00; 
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x555500;
      preSyncPattern2 = preSyncPattern1 ^ 0x00ffff00; // with inverted preamble pattern
      break;

    case 20: // 20 bit preamb
      preSyncMask = 0xfffffff0; 
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x555550;
      preSyncPattern2 = preSyncPattern1 ^ 0x00fffff0; // with inverted preamble pattern
      break;

    case 24: // 24 bit preamb
      preSyncMask = 0xffffffff;
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x555555;
      preSyncPattern2 = preSyncPattern1 ^ 0x00ffffff; // with inverted preamble pattern
      break;

    default:
      requestedPreamble = DEFAULT_PREAMBLE_BITS;
      config.putUInt("PREAMBLE", requestedPreamble);
      preSyncMask = 0xffff0000;
      preSyncPattern1 = (STARTEND_FLAG << 24) | 0x550000;
      preSyncPattern2 = preSyncPattern1 ^ 0x00ff0000;
      break;
  }

  ph_preamble = requestedPreamble;
}

void ph_setup(void)
{
  // configure data pins as inputs
  gpio_set_direction(CLOCK0_PIN, GPIO_MODE_INPUT);    // DATA_CLK pin as input
  gpio_set_direction(DATA0_PIN, GPIO_MODE_INPUT);
  gpio_set_direction(CLOCK1_PIN, GPIO_MODE_INPUT);    // DATA_CLK pin as input
  gpio_set_direction(DATA1_PIN, GPIO_MODE_INPUT);
  fifo_reset();

  ph_setup_sync();

  ph_setup_sync(); // pattern matching for preamble + start flag depends on preamble length

  // hop mode
  if (config.getUInt("HOP") != HOP_AUTO)
    ph_radio_channel = config.getUInt("HOP"); // fixed channel
  ph_hop = config.getUInt("HOP"); // make copy for int handler

  if (config.getBool("TEST")) resetPositions();

  // setup run time flags copies
  ph_debug = config.getBool("DEBUG");
  ph_test = config.getBool("TEST");
  ph_hop = config.getUInt("HOP");
  ph_preamble = config.getUInt("PREAMBLE");
}

// check if we should hop channel
// called from main loop after flag set in int handler ph_restart
// which will have cleared buffers, etc. for new channel
void ph_chk_hop() {
  if (!ph_do_hop) return;

  detachInterrupt(digitalPinToInterrupt(CLOCK0_PIN));
  ph_do_hop = false;

  if (!config.getBool("TEST")) {
    uint8_t mode = config.getUInt("HOP");
    ph_radio_channel = mode == HOP_AUTO
        ? ph_radio_channel ^ 1
        : mode;
  }
  ph_start(0);
}

// simplified bit handler radio0
// interrupt handler for receiving raw modem data via DATA/DATA_CLK pins
// disables interrupts at end of packet OR when error
void IRAM_ATTR ph_irq_handler0(void) {
  if (ph_do_hop) return;

  // read data bit first (to reduce clk delay) and decode NRZI
  uint8_t data_bit = gpio_get_level(DATA0_PIN);
  if (processNRZIBit(0, data_bit) == RESTART_RX ) {
    LED_OFF;
    // A single noise spike should not trigger a channel hop. Require a short streak of invalid restarts
    // before we abandon the current channel on a single-radio receiver.
    if (!got2ndRadio && !ph_test && ph_hop == HOP_AUTO) {
      ph_invalid_restart_count[0]++;
      if (ph_invalid_restart_count[0] >= PH_INVALID_RESTART_HOP_THRESHOLD) {
        ph_invalid_restart_count[0] = 0;
        ph_do_hop = true; // flag main loop to swap chan and restart handler (can't use radio SPI from inthandler!)
        return;
      } 
    }
    ph_restart(0, data_bit); // restart recvr ready for another packet
  }
}
// simplified bit handler radio1
// interrupt handler for receiving raw modem data via DATA/DATA_CLK pins
void IRAM_ATTR ph_irq_handler1(void) {
  // read data bit first (to reduce clk delay) and decode NRZI
  uint8_t data_bit = gpio_get_level(DATA1_PIN);
  if (processNRZIBit(1, data_bit) == RESTART_RX ) {
    ph_restart(1, data_bit);
    LED_OFF;
  }
}

/*
  AIS Bitstream decoder

  Radio has 256bit (max.) Slot frames:
    > Up to 24bits training/preamble bit pattern (0101... or 1010...)
    > Start flag 0x7e
    > Data - 168bits if one slot (BUT up to 5 sequential 256b slots can be used for a single packet transfer, 256 x 4 + 168 = 1192bits (149bytes)
      Data is sent as 6 bit values packed into reversed 8bit bytes - sent LSB first with a zero stuff bit inserted every 5 '1's.
      ITU-R A2-3.3.7 specified lsb first msg format
    > 16bit CRC (FRC)
    > End flag 0x7e
    > padding (includes space for any stuff bits included in data).

    Data is added to fifoBuffer.  1st byte is channel number, 2nd byte is start of packet data (msg type #) + 16bit CRC and, at the 
    end, the total number of bits added to the FIFO (incl ch# & crc but NOT the bitcount16 or end flag).

    Process:
    1. Look for a bit pattern match for the preamble + start byte.
    2. Allocate fifo space for new packet (if fifo full discard the packet). Save channel number byte into fifo
    3. Prefetch the first 8 bits (used to look-ahead for end flag byte) then process payload data as recd.
    4. Check the bit count is less than the max_bit_cnt for this packet type (default is 168)
    5. Check if a stuff bit is expected and that it is zero.  If not a stuff bit: 
      a. Save bit to fifo
      b. crc bit
      c. If this is the 1st complete packet byte recd, lookup the # of bits there should be in this packet type.
    6. If end flag detected (in look ahead buffer) AND correct # bits have been recd AND the crc is correct, save the 
       bitcount to fifo and move to next fifo slot.

    FIFO packet entry format:
        <ch8><packet data><crc16><bitcount16>

    Handler restart/errors:
    - Too many bits recd for msg type.
    - Not enough bits recd for msg type.
    - Invalid msg type value (1-27 are valid).
    - CRC doesn't match data recd.
    - Invalid/missing stuff bit. 
    
  https://stackoverflow.com/questions/72360465/crc16-ccitt-for-shipborne-ais#72362527

   AIS xmt Bit ordering and encoding
  =================================
  See ITU_R A2-3.3.7 for full description.
  
  Packet Structure
  ----------------
  Payload - "139Lg1..."
  bitstream (lhs bit is received first)
  preamble:    010101010101010101010101 (max 24bits)
  start flag:  01111110
  payload:     00100000 01001100 00111010 00111101 00111000 000001001010000000011010111010001000111000010011000001011001100000001110111000010011011011111001000000000000000000000000000000000
  crc:         00000010 01110100
  end flag:    01111110
  
  Payload decoding:
  Bytes are bit-reversed before transmit - lsb first (un-reversed below!)
    byte1    byte2    byte3    byte4    byte5
  7------0 7------0 7------0 7------0 7------0
  00000100 00110010 01011100 10111100 00011100
  extract/decode 6bit ascii bytes:
  5----0
  000001                                       = '1'
        00 0011                                = '3'
               0010 01                         = '9'
                      011100                   = 'L'
                             101111            = 'g'
                                   00 0001     = '1'
  
*/
// This method must complete in a few microseconds, worst case!
uint8_t IRAM_ATTR processNRZIBit(uint8_t radio, uint8_t bit) {
  uint8_t decodedBit = !(mLastNRZIBit[radio] ^ bit);
  // precalc fifo buffer byte offset
  FIFO_PTR_TYPE mFifoByteOffset = (fifo_packets[radio][fifo_packet_in[radio]] + (mBitCount[radio] >> 3)) & FIFO_BUFFER_MASK; 
  mLastNRZIBit[radio] = bit;
  mbitBuffer[radio] >>= 1; // make space at bit31
  mbitBuffer[radio] |= decodedBit << 31; // add to bit31 of window for preamble, sync and end byte detection
  
  switch (mBitState[radio]) {
    case BIT_STATE_PREAMBLE_SYNC:
    {
      if ( ((mbitBuffer[radio] & preSyncMask) == preSyncPattern1) || ((mbitBuffer[radio] & preSyncMask) == preSyncPattern2)) { // check for preamble and start flag
        FIFO_PTR_TYPE nextPacket = (fifo_packet_in[radio] + 1) & FIFO_PACKET_MASK;
        FIFO_PTR_TYPE fifoWriteOffset = fifo_packets[radio][fifo_packet_in[radio]];
        FIFO_PTR_TYPE fifoReadOffset = fifo_packets[radio][fifo_packet_out[radio]];
        uint16_t usedBytes = (fifoWriteOffset - fifoReadOffset) & FIFO_BUFFER_MASK;
        uint16_t freeBytes = FIFO_BUFFER_SIZE - usedBytes;
        if (nextPacket == fifo_packet_out[radio] || freeBytes < (MAX_AIS_DATA_BYTES + 3))
          return RESTART_RX; // discard the frame while the FIFO is full

        LED_ON;
        fifo_buffer[radio][mFifoByteOffset] = got2ndRadio ? radio : ph_radio_channel; // store channel# in fifo packet buffer posn0
        ++mFifoByteOffset &= FIFO_BUFFER_MASK;
        mBitState[radio] = BIT_STATE_PREFETCH;

      } else if (!got2ndRadio && ph_hop == HOP_AUTO) { // if 1 radio channel hop if no syncflag found
        if (--ph_hop_counter == 0) 
          return RESTART_RX; // triggers a channel hop
      }
      break;
    }

    case BIT_STATE_PREFETCH:
    {
      // prefetch the 1st 8 packet bits into the MSByte of mbitBuffer so we can 'look ahead' for the end flag byte
      ++mBitCount[radio]; // count prefetch bits, is also offset past chan # in fifo
      if (mBitCount[radio] == 8) {
        // check if msgid is valid (doesn't have stuff bits!) - in b2-6 of the 1st 8 bits recd (no stuff bits as only 5bits and < 28)
        uint8_t msgID = (mbitBuffer[radio] >> 26) & 0x1f;
        if (msgID == 0 || msgID > 27) // msg id 1-27?
          return RESTART_RX; // invalid ID#
        ph_max_bit_cnt[radio] = msgBitCount[msgID] + 8 + 16; // get correct # of bits expected for this msg + ch# + crc16
        mBitState[radio] = BIT_STATE_IN_PACKET;
      }
      break;
    }

    case BIT_STATE_IN_PACKET:
    {
      if (mBitCount[radio] > ph_max_bit_cnt[radio]) {
        if (ph_debug) ESP_LOGD("PH", "bitCnt xpct: %i got:%ibits)\n", ph_max_bit_cnt[radio], mBitCount[radio]);
        return RESTART_RX; // too many bits in packet, probably noise so restart
      }

      // process the 8th last bit we received - if last bit in data section the end flag byte will be the MSB of the bitBuffer
      decodedBit = (mbitBuffer[radio] >> 23) & 0x01;
      uint8_t ignoreBit = 0;

      // check for a stuff bit
      if (mOneBitCount[radio] == 5) {		// do we expect one...
        if (decodedBit) {  // if stuff bit != zero then packet is invalid
          if (ph_debug) ESP_LOGD("PH", "stfB ch%i bcnt: %i bfr:0x%08X\n", ph_radio_channel, mBitCount[radio], mbitBuffer[radio]);
          return RESTART_RX; // reset state machine
        }
        ignoreBit = 1; // bit is a zero stuff bit so don't add it to the packet buffer
      }

      if (decodedBit) ++mOneBitCount[radio]; // count ones for stuff-bit detection, resets to 0 on zero bit
      else mOneBitCount[radio] = 0; // also clrs cnt if a stuff bit has been detected

      // stuff bits arent' crc'ed or saved to the packet
      if (!ignoreBit) {
        // Save bit into fifo lsb first (1st bit recd is 2nd 6bit byte b4 - 45012345!)
        bitWrite(fifo_buffer[radio][mFifoByteOffset], mBitCount[radio]++ & 0x0007, decodedBit); // count valid bits recd (incl ch# & crc16 but NOT bitcount16 or end flag)
        if ((decodedBit ^ rx_crc[radio]) & 0x0001)					// CCITT CRC calculation (according to Dr. Dobbs)
          rx_crc[radio] = (rx_crc[radio] >> 1) ^ 0x8408;
        else
          rx_crc[radio] >>= 1;
      }
 
      // Have we just prefetched an end flag byte (last bit recd could be a stuff bit but we still check!)
      if (mbitBuffer[radio] >> 24 == STARTEND_FLAG && mBitCount[radio] == ph_max_bit_cnt[radio]) { // got a complete packet?
        // the packet crc (last two bytes) is also crc'ed so the result is a constant RX_CRC.
        if (rx_crc[radio] == RX_CRC) {
          ph_invalid_restart_count[radio] = 0;
          // store bitCount in last two bytes of fifo packet for NMEA handler
          // [byteOffset] is the last byte we added a bit to.
          fifo_buffer[radio][++mFifoByteOffset & FIFO_BUFFER_MASK] = mBitCount[radio] >> 8;      // msb
          fifo_buffer[radio][++mFifoByteOffset & FIFO_BUFFER_MASK] = mBitCount[radio] & 0x00ff;  // lsb
          fifo_packet_in[radio] = ++fifo_packet_in[radio] & FIFO_PACKET_MASK;               // save start of new packet in fifo
          fifo_packets[radio][fifo_packet_in[radio]] = ++mFifoByteOffset & FIFO_BUFFER_MASK;	    // store next empty pkt position in packet table
          // fifo content now: <ch8><payload bits><crc16><bitcount16>

        } else {
          if (ph_debug) ESP_LOGD("PH", "crc/cntERR ch%i 0x%04X xpct:%i got:%i\n", ph_radio_channel, rx_crc[radio], ph_max_bit_cnt[radio], mBitCount[radio]);
        }
        return RESTART_RX;
      }
      break;
    }
  }
  return NO_ACTION;
}

// start new packet reception
void IRAM_ATTR ph_restart(uint8_t radio, uint8_t bit) {
  // reset packet handler state machine
  mOneBitCount[radio] = 0;
  mLastNRZIBit[radio] = bit;
  mBitCount[radio] = 0;
  mbitBuffer[radio] = 0;
  ph_max_bit_cnt[radio] = 168 + 8;            // default packet bit length
  rx_crc[radio] = 0xffff;                     // reset CRC for new packet
  ph_hop_counter = (ph_preamble + 8) * 2;     // # bits to wait for preamble+startflag
  mBitState[radio] = BIT_STATE_PREAMBLE_SYNC; // next state: wait for training sequence
}

// start a radio & packet handler, including ISR using current radio channel
void ph_start(uint8_t radio) {
  ph_invalid_restart_count[radio] = 0;

  ph_last_error = PH_ERROR_NONE;
  ph_restart(radio, radio ? gpio_get_level(DATA1_PIN) : gpio_get_level(DATA0_PIN)); // startup the packet handler
  // 4463 updates data output ~10uS after the FALLING edge of the clock (scope verified 25/7/26)
  // so we sample data pin just after the RISING edge
  if (!config.getBool("TEST")) {
    uint8_t chan = got2ndRadio ? radio : ph_radio_channel;
    radio_start_rx(radio, chan, 0, 0, RADIO_STATE_NO_CHANGE, RADIO_STATE_NO_CHANGE, RADIO_STATE_NO_CHANGE); // ch0 or ph_channel
    delayMicroseconds(100); // allow radio to start up
    attachInterrupt(digitalPinToInterrupt(radio ? CLOCK1_PIN : CLOCK0_PIN), radio ? ph_irq_handler1 : ph_irq_handler0, RISING ); // enable interrupt-based capture on clock pin
  }
}

// stop both radios receiving and processing packets
void ph_stop(void) {
  if (!config.getBool("TEST")) {
    detachInterrupt(digitalPinToInterrupt(CLOCK0_PIN));
	  if (got2ndRadio) detachInterrupt(digitalPinToInterrupt(CLOCK1_PIN));
  }
  delayMicroseconds(104); // allows inthanlder to complete the handling of any last bit
}

uint8_t ph_get_radio_channel(void) {
	return ph_radio_channel;
}

int16_t ph_get_radio_dbm(uint8_t radio) {
  return ph_radio_dbm[radio];
}

void ph_update_dbm() {
  if (config.getBool("TEST")) return;
  static uint32_t dbmTimer = millis();
  if ((millis() - dbmTimer) > DBM_CHECK_TIME) {
    dbmTimer = millis();
    radio_frr_read(0, 'A', 1);         // get current rssi
    ph_radio_dbm[0] = RADIO_RSSI_TO_DBM(radio_buffer.data[0]); // update rssi/dbm
    if (got2ndRadio) {
      radio_frr_read(1, 'A', 1);         // get current rssi
      ph_radio_dbm[1] = RADIO_RSSI_TO_DBM(radio_buffer.data[0]); // update rssi/dbm
    }        
  }
}

// encode and send one bit for packet handler self-test
// using ch0 radio
void test_ph_send_bit_nrzi(uint8_t tx_bit) {
	// NRZI = toggle data pin for sending 0, keep state for sending 1
	// wait a while to roughly emulate 9600 baud
	delayMicroseconds(52);	// 104us = 9600 baud
	if (tx_bit == 0)
		gpio_set_level(DATA0_PIN, !gpio_get_level(DATA0_PIN));
	delayMicroseconds(52);
  ph_irq_handler0();			// call interrupt handler to process this bit
//if (config.getBool("DEBUG")) Serial.print(tx_bit ? '1' : '0');
}

void test_ph_send_bit_nrzi_stf(uint8_t bit) {
  test_ph_send_bit_nrzi(bit);
  if (bit) one_count[0]++;
  else one_count[0] = 0;
  // stuff with 0 after five consecutive 1's
  if (one_count[0] == 5) {
    test_ph_send_bit_nrzi(0);
    one_count[0] = 0;
  }
}

void sendSync() {  // send sync word
  uint8_t sbyte = AIS_SYNC_WORD;
  for (int i = 7; i != -1; i--)
    test_ph_send_bit_nrzi(bitRead(sbyte, i));
}

// msb 1st?
void addBits(uint16_t start, uint16_t count, uint32_t val) {
//Serial.printf("st:%i, cnt:%i val:%i\n", start,count,val);
  for (int i = count - 1; i >= 0; i--) {
      bitWrite(aisBits[start >> 3], start & 0x07, (val >> i) & 1);
      start++;
  }
}

// ais sentence text field encoding
char convertTo6Bit(char c) {

  uint8_t value = 0; // default value
  c = toupper(c);

  if (c >= 'A' && c <= 'Z')
    value = c - 'A' + 1;
  else if (c >= '0' && c <= '9')
    value = c - '0' + 48;
  else if (c == ' ')
    value = 32;
  else if (c == '@')
    value = 0;
  else if (c == '[')
    value = 27;
  else if (c == '\\')
    value = 28;
  else if (c == ']')
    value = 29;
  else if (c == '^')
    value = 30;
  else if (c == '_')
    value = 31;
  else if (c == '!')
    value = 33;
  else if (c == '"')
    value = 34;
  else if (c == '#')
    value = 35;
  else if (c == '$')
    value = 36;
  else if (c == '%')
    value = 37;
  else if (c == '&')
    value = 38;
  else if (c == '\'')
    value = 39;
  else if (c == '(')
    value = 40;
  else if (c == ')')
    value = 41;
  else if (c == '*')
    value = 42;
  else if (c == '+')
    value = 43;
  else if (c == ',')
    value = 44;
  else if (c == '-')
    value = 45;
  else if (c == '.')
    value = 46;
  else if (c == '/')
    value = 47;
  else if (c == ':')
    value = 58;
  else if (c == ';')
    value = 59;
  else if (c == '<')
    value = 60;
  else if (c == '=')
    value = 61;
  else if (c == '>')
    value = 62;
  else if (c == '?')
    value = 63;
  return value;
}

// convert to 6bit char values then addbits (start, 6, val)
void addStr(const uint16_t start, const uint16_t count, char * str) {
  uint8_t index = 0;
  for (int i = 0; i < count; i += 6) {
    uint8_t c = index < strlen(str) ? convertTo6Bit(str[index]) : 0;
    addBits(start + i, 6, c);
    index++;
  }
}

/** 
 * Sends test AIS type1 'track' sentences to packet handler based on the vessels[] table start 
 * coord/sog/cog.  Gets called once per sec (when GPS updates) and sends half of the vessels table per call.
 * Every 2nd call (every 2secs) the vessel position is updated by the dlat/dlng values pre-calculated in ph_setup()
 * 
 * Every 4th call (4 secs) a type5 message is also sent for any vessel that has a valid type5ptr (to type5 data)
*/
void ph_send_vessels_ais() {
  static uint8_t half = 0;
  uint8_t vindex = (half & 1) ? numVessels / 2 : 0;
  half++;
  /*
    type1 msg:
    0-5 6 Message Type = 1
    6-7 2 Repeat Indicator Message repeat count = 0 for no repeat
    8-37 30 MMSI mmsi u 9 decimal digits
    38-41 4 Navigation Status status  = 0000 for motor underway
    42-49 8 Rate of Turn (ROT) = 0
    50-59 10 Speed Over Ground (SOG)
    60-60 Position Accuracy
    61-88 28 Longitude Minutes/10000 (see below)
    89-115 27 Latitude Minutes/10000 (see below)
    116-127 12 Course Over Ground (COG) course Relative to true north, to 0.1 degree precision
    128-136 9 True Heading (HDG) 511 = not available.
    137-142 6 Time Stamp Second of UTC timestamp 60d (0x3c) = n/avail
    143-144 2 Maneuver Indicator 
    145-147 3 Spare
    148-148 1 RAIM flag
    149-167 19 Radio status
*/
  // send half of the number of vessels in table every 1 second
  for (uint8_t vesselIdx = vindex; vesselIdx < (vindex + (numVessels / 2)); vesselIdx++) {
    if (half & 0x02 && vessels[vesselIdx].type5ptr != nullptr) {
      /* type5 msg
      0-5 6 Message Type = 1
      6-7 2 Repeat Indicator Message repeat count = 0 for no repeat
      8-37 30 MMSI mmsi u 9 decimal digits
      38-39 2 AIS Version ais_version u 0=[ITU1371], 1-3 = future editions
      40-69 30 IMO Number imo u IMO ship ID number
      70-111 42 Call Sign callsign t 7 six-bit characters
      112-231 120 Vessel Name shipname t 20 six-bit characters
      232-239 8 Ship Type shiptype e See "Codes for Ship Type"
      240-248 9 Dimension to Bow to_bow u Meters 
      249-257 9 Dimension to Stern to_stern u Meters
      258-263 6 Dimension to Port to_port u Meters
      264-269 6 Dimension to Starboard to_starboard u Meters
      270-273 4 Position Fix Type epfd e See "EPFD Fix Types"
      274-277 4 ETA month (UTC) month u 1-12, 0=N/A (default)
      278-282 5 ETA day (UTC) day u 1-31, 0=N/A (default)
      283-287 5 ETA hour (UTC) hour u 0-23, 24=N/A (default)
      288-293 6 ETA minute (UTC) minute u 0-59, 60=N/A (default)
      294-301 8 Draught draught U1 Meters/10
      302-421 120 Destination destination t 20 6-bit characters
      422-422 1 DTE dte b 0=Data terminal ready, 1=Not ready (default).
      423-423 1 Spare x Not used
      */
      // construct type5 ais bitstream
      memset(aisBits, 0, sizeof(aisBits)); // clear bitstream buffer
      addBits(0, 6, 5); // msg type = 5
      addBits(8, 30, vessels[vesselIdx].mmsiSecs); // mmsi as uint32
      addBits(40, 30, vessels[vesselIdx].type5ptr->IMO); // msg type = 5
      addStr(70, 42, vessels[vesselIdx].type5ptr->callsign);
      addStr(112, 120, vessels[vesselIdx].type5ptr->name);
      addBits(232, 8, vessels[vesselIdx].type5ptr->type);
      addBits(240, 9, vessels[vesselIdx].type5ptr->toBow);
      addBits(249, 9, vessels[vesselIdx].type5ptr->toStern);
      addBits(258, 6, vessels[vesselIdx].type5ptr->toPort);
      addBits(264, 6, vessels[vesselIdx].type5ptr->toStbd);
      addBits(274, 4, vessels[vesselIdx].type5ptr->ETA_MM);
      addBits(278, 5, vessels[vesselIdx].type5ptr->ETA_dd);
      addBits(283, 5, vessels[vesselIdx].type5ptr->ETA_hh);
      addBits(288, 6, vessels[vesselIdx].type5ptr->ETA_mm);
      addBits(294, 8, vessels[vesselIdx].type5ptr->draught);
      addStr(302, 120, vessels[vesselIdx].type5ptr->dest);
      addBits(422, 1, 1); // DTE not ready = 1
      test_ph_send_packet(424);
    }

    // construct type1 ais bitstream
    memset(aisBits, 0, sizeof(aisBits)); // clear bitstream buffer
    addBits(0, 6, 1); // msg type = 1
    addBits(128, 9, 0x1ff); // true heading n/a
    addBits(137, 6, 0x3c); // time stamp n/a
    addBits(8, 30, vessels[vesselIdx].mmsiSecs); // mmsi as uint32
    addBits(89, 27, uint32_t(vessels[vesselIdx].lat * 600000.0));
    addBits(61, 28, uint32_t(vessels[vesselIdx].lng * 600000.0));
    addBits(116, 12, uint16_t(vessels[vesselIdx].cog * 10.0));
    addBits(50, 10, uint16_t(vessels[vesselIdx].sog * 10.0));

    updatePosition(vessels[vesselIdx], GPS_TEST_MSG_TIME_MS * 2.0);
    test_ph_send_packet(168); // encode & send to packet handler
  }
}

// send NMEA encoded AIS vessel payload in aisBits to packet handler for self-test
void test_ph_send_packet(uint16_t len) {
  // convert bitstream to 6-bit ASCII in aisString
  len = ((len + 5) / 6) * 6; // round up to nearest 6 bit byte
  for (int i = 0; i < len; i += 6) { // bitstream length
    if ((i / 6) >= (sizeof(aisString) - 1)) break;
    uint8_t nmea_byte = 0;
    for (int j = i; j < (i + 6); j++) {
      nmea_byte <<= 1;
      if (bitRead(aisBits[j >> 3], j & 0x07)) 
        nmea_byte |= 1;
    }
    nmea_byte += (nmea_byte < 40) ? 48 : 56; // convert to 8bit ASCII
    aisString[i / 6] = nmea_byte;
  }
  aisString[len / 6] = 0; // terminate string
//Serial.printf(">>> aisStr: %s\n", aisString);

  // emulating AIS communication received from modem
	// wraps aisString payload into an ais message packet and sends it to packet handler
	int8_t i;
	uint8_t j = 0;
	uint16_t tx_crc = 0xffff;
	uint8_t asc_byte = 0;
  uint8_t tx_byte = 0;
  uint8_t tx_bit_count = 0;
  uint8_t asc_bit_count = 0;

	// send 24 bit preamble as per ITU-R spec!
	for (i = 24; i != 0; i--)
		test_ph_send_bit_nrzi(i & 0x01);

	// send sync word
	sendSync();

	// send packet
  while (aisString[j]) {
    // fetch next character and convert NMEA ASCII to 6-bit binary
	  while (tx_bit_count != 8) {
			if (asc_bit_count == 0) {
        asc_byte = aisString[j] - 48;
        if (asc_byte > 40)
          asc_byte -= 8;
        asc_bit_count = 6;
        j++;
      }

      // shift new ascii bit5..0 into transmission byte b7..2 (b0..1 will be b5..4 of NEXT ascii byte!)
      tx_byte <<= 1;
      if (asc_byte & 0x20)
        tx_byte |= 0x01;
      tx_bit_count++;
      asc_byte <<= 1;
      asc_bit_count--;
    }
    
    // for 1st byte sent, b7..2 are b5..0 of 1st ascii val, b1..0 are b5..4 of 2nd ascii value
    // sends lsb first
    while (tx_bit_count != 0) {
      uint8_t bit = tx_byte & 0x01;
      test_ph_send_bit_nrzi_stf(bit);
      if ((bit ^ tx_crc) & 0x0001) 				// CCITT CRC calculation (according to Dr. Dobbs)
        tx_crc = (tx_crc >> 1) ^ 0x8408;
      else
        tx_crc >>= 1;
      tx_byte >>= 1;
      tx_bit_count--;
    }
  }
  // finish calculation of CRC
  tx_crc = ~tx_crc;
  // send CRC LSB first
  for (i = 0; i != 16; i++)
    test_ph_send_bit_nrzi_stf(bitRead(tx_crc, i));

  // send sync word
  sendSync();
  delayMicroseconds(104); // allow last bit to be processed by int handler
//  if (config.DEBUG) Serial.println("Test pkt sent ....\n");
}
