/*
 * NMEA library. Encodes raw AIS data from FIFO and sends through UART
 * Author: Adrian Studer
 * License: CC BY-SA Creative Commons Attribution-ShareAlike
 *          https://creativecommons.org/licenses/by-sa/4.0/
 *          Please contact the author if you want to use this work in a closed-source project
 */

#include <Arduino.h>
#include <inttypes.h>

#include <WiFi.h>
#include "AsyncUDP.h"
#include "webservers.h"

#include "defines.h"
#include "config.h"
#include "fifo.h"
#include "nmea.h"
#include "stats.h"
#include "packet_handler.h"
#include "TinyGPS++.h"
#include "AISjr.h"
#include "radio.h"
#include "testData.h"

extern Preferences config;
extern QueueHandle_t nmeaSentences;
extern bool got2ndRadio;

void nmea_push_char(char c);
void nmea_decode_packet(uint8_t radio, uint16_t packet_bitsize, char *payload);
static uint32_t watchdogTimer = millis();

#define NMEA_MAX_AIS_PAYLOAD 60		// six-bit AIS character payload per NMEA sentence (we add 22 chrs in nmea_process)
#define NMEA_AIS_BITS (NMEA_MAX_AIS_PAYLOAD * 6)  // # of packet bits per sentence, 6 bits per NMEA AIS payload byte
#define NMEA_LEAD "!AIVDM,"		// static start of NMEA sentence
#define NMEA_LEAD_CRC	'A' ^ 'I' ^ 'V' ^ 'D' ^ 'M' ^ ','		// CRC for static start of sentence
char nmea_buffer[NMEA_MAX_SENTENCE_LEN + 1];  // NMEA sentence and terminator
char ais_payload[((((MAX_AIS_DATA_BITS + 7) / 8) * 8 + 5) / 6) + 1];
uint8_t nmea_buffer_index;				// current buffer position
uint8_t nmea_crc;						// calculated CRC

uint8_t nmea_message_id = 0;			// sequential message id for multi-sentence message

const uint8_t pkt_overhead = 8 + 16; // chan + crc bit count

// check Serial1 for nmea data from other devices
static uint8_t nmeaIdx = 0;
static char nmeaInputBuffer[NMEA_MAX_SENTENCE_LEN + 1] = {0}; // incl space for terminator
static uint8_t gpsIndex = 0;
uint32_t msgTimer = 0; // test message delay timer
TinyGPSPlus gps;
int NodeAddress;                    // To store last Node Address

const char* navStat[16] = {
  "Motor",
  "Anchor",
  "No comand",
  "Restricted",
  "Draught constr",
  "Moored",
  "Aground",
  "Fishing",
  "Sail",
  "unknown",
  "unknown",
  "Tow astern",
  "Tow side",
  "unknown",
  "AIS_SART",
  "unknown"
};

const char* getTurn(int8_t rate) {
  const char* turnRate[6] = {
    "unknown",
    "left",
    "fast left",
    "no",
    "right",
    "fast right"
  };
  uint8_t msg = 0;
  if (rate == -128) msg = 0;
  else if (rate == -127) msg = 1;
  else if (rate <= -1) msg = 2;
  else if (rate == 0) msg = 3;
  else if (rate == 127) msg = 5;
  else if (rate <=126) msg = 4;
  return turnRate[msg];
}

const char* getType(uint8_t t) {

  if (t < 20) return "unknown";
  else if (t < 30) return "Wing in ground";
  else if (t == 30) return "Fishing";
  else if (t < 33) return "Towing";
  else if (t == 33) return "Dredging";
  else if (t == 34) return "Diving";
  else if (t == 35) return "Military";
  else if (t == 36) return "Sailing";
  else if (t == 37) return "Pleasure";
  else if (t == 40) return "Rsvd";
  else if (t < 50) return "High speed";
  else if (t == 50) return "Pilot";
  else if (t == 51) return "Search & Rescue";
  else if (t == 52) return "Tug";
  else if (t == 53) return "Tender";
  else if (t == 54) return "Anti-pollution";
  else if (t == 55) return "Law Enforcement";
  else if (t < 58) return "Local";
  else if (t == 58) return "Medical";
  else if (t == 59) return "Nocombatant";
  else if (t < 70) return "Passenger";
  else if (t < 80) return "Cargo";
  else if (t < 90) return "Tanker";
  else if (t < 95) return "Hazardous";
  else return "Other";
};

String jsonEscape(const char *value) {
  String escaped = "\"";
  if (value != nullptr) {
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(value); *p != 0; p++) {
      switch (*p) {
        case '"': escaped += "\\\""; break;
        case '\\': escaped += "\\\\"; break;
        case '\b': escaped += "\\b"; break;
        case '\f': escaped += "\\f"; break;
        case '\n': escaped += "\\n"; break;
        case '\r': escaped += "\\r"; break;
        case '\t': escaped += "\\t"; break;
        default:
          if (*p < 0x20) {
            escaped += "\\u00";
            escaped += nmea_hex[*p >> 4];
            escaped += nmea_hex[*p & 0x0f];
          } else {
            escaped += static_cast<char>(*p);
          }
          break;
      }
    }
  }
  escaped += "\"";
  return escaped;
}

//=================================================
  
void nmea_init() {
  Serial1.begin(config.getUInt("NMEAIN_BAUD") * 100, SERIAL_8N1, SERIAL1_RXPIN, SERIAL1_TXPIN);  // NMEA data input
}

double toRad(double deg) {
  return deg * (M_PI / 180.0);
}

// convert degrees to NMEA format ddmm.ddd
// returns more than 3 decimal places so truncate as required
double toDegMin(double deg) { // to NMEA format ddmm.mmm
  const int16_t degs = int16_t(deg);
  const double mins = float(deg - degs) * 60.0;
  return (degs * 100) + mins;
}

uint32_t tohhmmss(uint16_t sec) {
  const uint8_t hours = sec / 3600;
  const uint8_t mins = (sec % 3600) / 60;
  const uint8_t secs = (sec % 3600) % 60;
  return (hours * 10000) + (mins * 100) + secs;
} 

// update lat/lng position for the vessel over time period
void updatePosition(vessel_t &vessel, uint32_t periodMs) {
  double distanceNm = vessel.sog * (periodMs / 1000.0 / 3600.0);
  double courseRad = toRad(vessel.cog);
  double cosLat = cos(toRad(vessel.lat));
  if (fabs(cosLat) > 1e-6)
    vessel.lng += (distanceNm * sin(courseRad)) / (60.0 * cosLat);
  if (vessel.lng > 180) vessel.lng -= 360; // wrap long
  if (vessel.lng < -180) vessel.lng += 360;

  vessel.lat = constrain(vessel.lat + (distanceNm * cos(courseRad)) / 60.0, -90.0, 90.0); 
}

void resetPositions() {
  for (int vesselIdx = 0; vesselIdx < numVessels; vesselIdx++) {
    vessels[vesselIdx].lat = vessels[vesselIdx].latStart;
    vessels[vesselIdx].lng = vessels[vesselIdx].lngStart;
  }
  // and our GPS location
  our.lat = our.latStart;
  our.lng = our.lngStart;
}

// If TEST mode:
//    If msgTimer expired encode/add AIS test mksgs for half of the vessels[] table to the fifo - nmea_process_packet will decode and queueu
//    them as NMEA sentences) plus one $GPRMC message to UDP/TCP/Serial.  Update vessel positions for next AIS message.
// ELSE:
//    Read NMEA input from Serial1 OR use test mode sentences.  
// Decode & add sentence to nmea queue
void nmea_input() {
  static uint16_t gpsCounter = 0;
  if (config.getBool("TEST")) {
    if ((millis() - msgTimer) > GPS_TEST_MSG_TIME_MS) { // delay should be 1sec for GPS updates!
      msgTimer = millis();
      // test packet handler with NMEA encoded AIS messages sent over radio0 channel
      ph_send_vessels_ais(); // send half the vessels AIS data every second (2 second update time for each vessel)
      // send GPS sentence
      if (gpsCounter == our.mmsiSecs) { // time to reset to start of track?
        gpsCounter = 0;
        resetPositions();
      } else {
        gpsCounter++; // seconds counter

        // construct nmea $GPRMC sentence
        int bufLen = snprintf(nmeaInputBuffer, NMEA_MAX_SENTENCE_LEN + 1, "$GPRMC,%i,A,%.3f,%c,%.3f,%c,%.1f,%.1f,%i,0,E,A*00\r\n",
            tohhmmss(millis() / 1000),
            abs(toDegMin(our.lat)),
            our.lat >= 0 ? 'N' : 'S',
            abs(toDegMin(our.lng)),
            our.lng >= 0 ? 'E' : 'W',
            our.sog,
            our.cog,
            211126      // any date will do!
          );
        if (bufLen >= NMEA_MAX_SENTENCE_LEN) 
          return; // sentence was too long  - truncated so bail
        // checksum the sentence
        uint8_t crc = 0;
        for (int i = 1; i < bufLen - 5; i++) // checksum - ignore '$' & stop before * chr
          crc ^= nmeaInputBuffer[i];
        nmeaInputBuffer[bufLen - 4] = nmea_hex[crc >> 4]; // add hex crc to sentence
        nmeaInputBuffer[bufLen - 3] = nmea_hex[crc & 0x0f];
//Serial.printf(">>> GPS:%s\n", nmeaInputBuffer);
        // add $GPRMC sentence to queue
        if (xQueueSend(nmeaSentences, nmeaInputBuffer, 0) != pdTRUE)
          Serial.println("GPS NMEA sentence queue full");
      
        for (int i = 0; i < bufLen; i++)
          gps.encode(nmeaInputBuffer[i]); // feed gps interpreter

        updatePosition(our, GPS_TEST_MSG_TIME_MS);
      }
    }

  } else { // check serial1 input for NMEA msgs
    if (Serial1.available()) {
      char c = Serial1.read();
      if (config.getUInt("GPS") == GPS_ONBD)
        gps.encode(c); // feed gps interpreter if onboard GPS is enabled
      if (nmeaIdx < NMEA_MAX_SENTENCE_LEN)
        nmeaInputBuffer[nmeaIdx++] = c;
      else { // sentence is too long
        nmeaIdx = 0;
        return;
      }
      // if sentence end queue msg if it starts with valid NMEA chr, ignoring $GP msgs if GPS_WEB is enabled to avoid data conflict.
      if (c == 0x0a) {
        nmeaInputBuffer[nmeaIdx] = 0;
        if (strchr("$!", nmeaInputBuffer[0]) != NULL 
            && (config.getUInt("GPS") == GPS_ONBD || (config.getUInt("GPS") == GPS_WEB && strncmp(nmeaInputBuffer, "$GP", 3) != 0))
           ) { 
          if (xQueueSend(nmeaSentences, nmeaInputBuffer, 0) != pdTRUE)
            Serial.println("NMEA sentence queue full");
        }
        nmeaIdx = 0;
      }
    }
  }
}


//---------------------------------------------------

/**
 * @brief Process next FIFO packet, convert to NMEA AIS sentence(s)
 *        and save in nmeasentence buffer.  Decode type1-3/5 AIS data and
 *        add to passed json String object.
 * 
 * @param radio radio fifo source
 * @param packet_bitsize # of bits in packet (could be MAX_AIS_DATA_BITS)
 *                        incl. ch & crc16
 * @param json json object to add decoded ais data to
 * @param vesselCount # of valid decoded ais sentences added to json 
 */
void nmea_process_packet(uint8_t radio, uint16_t packet_bitsize, String &json, uint8_t &vesselCount) {

  if (packet_bitsize > PKT_OVERHEAD && packet_bitsize <= (MAX_AIS_DATA_BITS + PKT_OVERHEAD))	{ // check for empty packet (has channel, crc & bitsize)

    // calculate number of fragments, NMEA allows 82 characters per sentence
    //			-> max 60 6-bit characters payload
    //			-> max 45 AIS 8b bytes (360 bits) per sentence
    uint16_t bitCount = packet_bitsize - PKT_OVERHEAD;							// Ignore packet channel# & CRC16

    uint8_t curr_fragment = 1;
    uint8_t total_fragments = (bitCount + (NMEA_AIS_BITS - 1)) / NMEA_AIS_BITS;
    
    // avoid sending garbage if fragment count does not make sense
    if (total_fragments > 9 || total_fragments == 0)
      return;

    nmea_decode_packet(radio, bitCount, ais_payload);
    uint8_t msgType = (ais_payload[0] - '0') & 0x3F;

    // change the (1-9) unique message id if this is a multi-sentence message
    if (total_fragments > 1){
      nmea_message_id++;
      if (nmea_message_id > 9) nmea_message_id = 1;		// keep message id 1-9
    }

    uint16_t payload_idx = 0;
    // create fragments
    while (bitCount > 0) {
      // prepare buffer and CRC
      strncpy(nmea_buffer, NMEA_LEAD, sizeof(NMEA_LEAD));	// copy lead-into buffer 
      nmea_buffer_index = sizeof(NMEA_LEAD) - 1;
      nmea_crc = NMEA_LEAD_CRC;

      // write fragment information, assumes total fragments always < 10
      nmea_push_char(total_fragments + '0');
      nmea_push_char(',');
      nmea_push_char(curr_fragment + '0');
      nmea_push_char(',');

      // write message id if there are multiple fragments
      if (total_fragments > 1)
        nmea_push_char(nmea_message_id + '0');
      nmea_push_char(',');

      // write channel information
      nmea_push_char(fifo_read_outbyte(radio, 0) + 'A');	// send radio channel (0=A, 1=B)
      nmea_push_char(',');

      // encode and write next NMEA_MAX_AIS_PAYLOAD bytes from AIS packet
      uint16_t fragment_bitsize = bitCount;
      if (fragment_bitsize > NMEA_AIS_BITS)
        fragment_bitsize = NMEA_AIS_BITS;

      const uint16_t fragment_chars = (fragment_bitsize + 5) / 6;
      const uint8_t stuff_bits = fragment_chars * 6 - fragment_bitsize;
      for (uint16_t i = 0; i < fragment_chars; i++)
        nmea_push_char(ais_payload[payload_idx++]);
      bitCount -= fragment_bitsize;
      curr_fragment++;

      // write stuff bit
      nmea_push_char(',');
      nmea_push_char(stuff_bits + '0');

      // write CRC
      uint8_t final_crc = nmea_crc;		// copy CRC as push_char will modify it
      nmea_push_char('*');
      nmea_push_char(nmea_hex[final_crc >> 4]);
      nmea_push_char(nmea_hex[final_crc & 0x0f]);
      nmea_push_char('\r');	// add CR/LF to end of sentence
      nmea_push_char('\n');
      nmea_push_char(0);
      
      // add sentence to queue
//Serial.printf(">>> Q %i:%s\n",uxQueueMessagesWaiting(nmeaSentences), nmea_buffer);
      if (xQueueSend(nmeaSentences, nmea_buffer, 0) != pdTRUE) {
        Serial.println("NMEA sentence queue full");
      }
    }

    // extract lat/lng/sog/cog and add to json object for map/terminal display.  Only for AIS type 1-3 & 5 messages.
    if (msgType == 5 || msgType < 4) {
      AIS ais(ais_payload); // extract AIS parameters from the already-decoded payload
      if (ais.get_mmsi()) {
        if (vesselCount == 0) json += ",\"vessels\":["; else json += ",";
        json += "{\"mmsi\":" + String(ais.get_mmsi());
        vesselCount++;
        if (msgType == 5) {
          if (ais.get_shipname() != nullptr) json += ",\"nme\":" + jsonEscape(ais.get_shipname());
          if (ais.get_callsign() != nullptr) json += ",\"call\":" + jsonEscape(ais.get_callsign());
          if (ais.get_shiptype()) json += ",\"type\":\"" + String(getType(ais.get_shiptype())) + "\"";
          if (ais.get_to_bow()) json += ",\"bow\":" + String((int)ais.get_to_bow());
          if (ais.get_to_stern()) json += ",\"stern\":" + String((int)ais.get_to_stern());
          if (ais.get_to_starboard()) json += ",\"stbd\":" + String((int)ais.get_to_starboard());
          if (ais.get_to_port()) json += ",\"port\":" + String((int)ais.get_to_port());
          if (ais.get_destination()) json += ",\"dst\":" + jsonEscape(ais.get_destination());
          if (ais.get_draught()) json += ",\"dft\":" + String((int)ais.get_draught() / 10.0, 1);
        } else { // 1..3
          if (ais.get_latitude() != 0x3412140) json+= ",\"lat\":" + String((double)ais.get_latitude() / 600000.0, 4);   // convert from raw AIS units (1/600000 degrees) to decimal degrees
          if (ais.get_longitude() != 0x6791AC0) json+= ",\"lng\":" + String(ais.get_longitude() / 600000.0, 4); 
          if (ais.get_COG() != 3600) json += ",\"cog\":" + String(ais.get_COG() / 10.0, 1);
          if (ais.get_SOG() != 1023) json += ",\"sog\":" + String(ais.get_SOG() / 10.0, 1);
          if (ais.get_rot() != -128) json += ",\"trn\":\"" + String(getTurn((int)ais.get_rot())) + "\"";
          if (ais.get_navStatus() < 16) json += ",\"nav\":\"" + String(navStat[(int)ais.get_navStatus() & 0x0f]) + "\"";
        }
        json += "}";
      }
    }
  }

  fifo_remove_packet(radio); // remove processed (or empty!) packet from fifo

}

// adds char to buffer and updates CRC
inline void nmea_push_char(char c)
{
	if (nmea_buffer_index < sizeof(nmea_buffer) - 1) {
    nmea_crc ^= c;
    nmea_buffer[nmea_buffer_index++] = c;
  } else
    nmea_buffer[nmea_buffer_index] = 0; // ensure null termination on overflow
}

/**
 * @brief Decode the FIFO bitstream once to AIS 6-bit ASCII.
 * 
 * @param radio FIFO source, 0 or 1
 * @param packet_bitsize Number of AIS payload bits, excluding channel and CRC
 * @param payload Output buffer for the decoded AIS payload
 * 
 */
void nmea_decode_packet(uint8_t radio, uint16_t packet_bitsize, char *payload)
{
  if (!packet_bitsize) {
    payload[0] = 0;
    return;
  }
  
	uint8_t raw_byte;
	uint16_t startBit = 8; // skip channel number

	uint8_t nmea_byte = 0;
	uint8_t nmea_bit = 6;
  uint16_t payload_index = 0;
  uint16_t bits_remaining = packet_bitsize;

	while (bits_remaining > 0) {
		raw_byte = fifo_read_outbyte(radio, startBit >> 3); // get 8 bits
    // 1st 8bits recvd in fifo byte: b7------0 <- 1st bit recd
    // 6bit ascii byte bits:          54321054 <- b0-1 are from 2nd 6bit byte but are xmted first!
    do {
			nmea_byte <<= 1;
			if (raw_byte & 0x80) nmea_byte |= 1;
			nmea_bit--;
			raw_byte <<= 1;
			startBit++;
      bits_remaining--;

			if (nmea_bit == 0) { // got a 6bit byte
  	    nmea_byte += (nmea_byte < 40) ? 48 : 56; // convert back to 8bit ASCII
				payload[payload_index++] = nmea_byte;
				nmea_byte = 0;
				nmea_bit = 6;
			}
    } while ((startBit & 0x07) && bits_remaining > 0);
	}

	// Pad any unfinished six-bit character with zero bits.
	if (nmea_bit != 6) {
    nmea_byte <<= nmea_bit;
    nmea_byte += (nmea_byte < 40) ? 48 : 56;
    payload[payload_index++] = nmea_byte;
  }
  payload[payload_index] = 0;
}

/**
 * @brief Process any AIS radio packet payload from fifo.  Convert to AIS NMEA sentences 
 * and save in nmea buffer.  For type1-3 & 5 msgs, construct a json string with data 
 * and send to websocket.  If Serial1 GPS location updated, include it.
 *  
 * JSON map:
 *   now:        current time miliss
 *   our:        data from Serial1 GPS module
 *   vessels[]:  array of vessel AIS posn data (type1-3/5 msgs) 
 *   status:     error status or ais msg data rates/dbM as text string, debug only 
*/
void nmea_sendJsonData() {
  
  String json = "{\"now\":" + String(millis()); // send current time to web page for display

  uint8_t vesselCount = 0;
  bool gotGPS = false;
  // check if any AIS packets have arrived in fifos
  uint16_t size = 0;
  for (uint8_t radio = 0; radio < (got2ndRadio ? 2 : 1); radio++) {
    while (size = fifo_get_packet(radio)) { // if got pkt process it
      stats_addStat(radio);
      nmea_process_packet(radio, size, json, vesselCount);   // process AIS packet, add NMEA sentence to queue and vessel data to JSON object (if type1-3/5) - then remove fifo packet
      watchdogTimer = millis();           // reset watchdog timer as we got a packet    
    }
  }

  if (vesselCount) {

    json += "]"; // terminate vessels array 

  } else { // if no ais pkts recd for 15secs, check if both radios are still in Rx mode - if not, reset them!

    if ((millis() - watchdogTimer > 15000) && !config.getBool("TEST")) {
      if (radio_request_device_state(0) != CURR_STATE_RX || (got2ndRadio && radio_request_device_state(1) != CURR_STATE_RX)) {
  //Serial.println("RADIO RESET");
        ph_stop();
        radio_setup();                // re-init radios
        ph_start(0);                  // start packet receiving radio0
        if (got2ndRadio) ph_start(1); // start packet receiving on radio1 if present
      }
      watchdogTimer = millis();
    }
  }

  // add any valid GPS data from any onboard gps module (or test data) to json object
  if ((config.getUInt("GPS") == GPS_ONBD || config.getBool("TEST")) && gps.location.isValid() && gps.location.isUpdated()) {
    gotGPS = true;
    json += ",\"our\":{\"lat\":" + String(gps.location.lat(), 6) + ",\"lng\":" + String(gps.location.lng(), 6);
    if (gps.course.isValid()) json += ",\"cog\":" + String(gps.course.deg());
    if (gps.speed.isValid()) json += ",\"sog\":" + String(gps.speed.knots());
    json += "}";
  }

  if (vesselCount || gotGPS) {
    if (config.getBool("DEBUG")) // send current packet rates if debug enabled
      json += ",\"status\":\"PPM A:" + String(stats_getPerMin(0)) + "(" +  String(ph_get_radio_dbm(0)) + "dBm) B:" + String(stats_getPerMin(1)) + "(" +  String(ph_get_radio_dbm(1)) + "dBm)\"";    
    json += "}\n";
//Serial.print(json);

    WSsend(json.c_str()); // send json object to web page via websocket
  }
}

// Send all available queued NMEA messages to UDP/TCP/Serial (NOT websocket)
// Sentences can originate from the Serial1 input, web socket (browser geolocation) or the ais radio processor.
// To reduce network traffic, we don't send until queue is half full OR NMEA_QUEUE_DELAY has expired
void nmea_sendSentences() {
  static uint32_t queueTimer = millis();

  if (uxQueueMessagesWaiting(nmeaSentences) >= (MAX_NMEA_QUEUE_LEN / 2) || (millis() - queueTimer > NMEA_QUEUE_DELAY)) {
    queueTimer = millis();
    char sentences[(NMEA_MAX_SENTENCE_LEN * MAX_NMEA_QUEUE_LEN) + 1] = {0}; // max. size of buffer for max sixe NMEA sentences
    uint16_t idx = 0;
    // read all sentences from queue into buffer until no more space left - includes terminator on last sentence
    while ((sizeof(sentences) - 1 - idx) >= NMEA_MAX_SENTENCE_LEN && xQueueReceive(nmeaSentences, &sentences[idx], 0) == pdTRUE) 
      idx = strlen(sentences); // point past end of last sentence read
    if (idx) {
      UDPsend(sentences);
      TCPsend(sentences);
      Serial.print(sentences);
    }
  }
}
