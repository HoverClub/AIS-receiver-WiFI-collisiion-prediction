#ifndef DEFINES_H
  #define DEFINES_H

#define VERSION "0.95" // software version

#define HEAP_STAT_TIME 2000 // mSecs - timer for heap stat output in DEBUG mode

// single recvr hop modes
enum hop_modes {
  HOP_A = 0,    // fixed channel A
  HOP_B = 1,    // fixed channel B
  HOP_AUTO = 2, // auto hop
  HOP_MAX
 };

 enum gps_modes {
  GPS_NONE = 0, // disabled
  GPS_ONBD = 1, // serial1 + I2C compass
  GPS_WEB = 2,  // from browser geolocation
  GPS_MAX
 };

 // default values for config
#define DEFAULT_SSID ""
#define DEFAULT_PASSWORD ""
#define DEFAULT_AP_SSID "AISWIFI"
#define DEFAULT_AP_IP IPAddress(10, 1, 1, 1) // default IP for soft AP
#define DEFAULT_AP_PASSWORD "AIS_WIFI"
#define DEFAULT_AP_SUBNET IPAddress(255, 255, 255, 0) // default subnet for soft AP
#define DEFAULT_NMEA_PORT 10110 // default port for NMEA
#define DEFAULT_NMEA_BAUD 1152  // default USB/serial baud rate / 100
#define DEFAULT_NMEAIN_BAUD 384 // default NMEA input serial1 baud rate / 100
#define DEFAULT_PREAMBLE_BITS 8 // default to 8bit preamble
#define DEFAULT_HOP HOP_A // default to chanA hop mode 
#define DEFAULT_MAPSIZE 8 // default map size in Lm
#define DEFAULT_CPA 2 // default closest point of approach in nmiles to trigger collision warning
#define COLL_CHECK_TIME 1000 // #mSecs betwen collison check updates
#define DNS_NAME "aiswifi" // wifi IP
#define DEFAULT_GPS_MODE 0
#define DEFAULT_TEST_MODE false
#define DEFAULT_DEBUG_MODE false

// WiFi
#define MAX_SSID_LEN 32
#define MIN_SSID_LEN 8
#define MAX_PASSW_LEN 63

#define NMEA_MAX_SENTENCE_LEN 82 // maximum NMEA sentence length incl cr/lf
#define MAX_NMEA_QUEUE_LEN 15 // max # of nmea sentence to queue AND send in one UDP/TCP packet (typ. network packet = 1200-1400bytes)
#define NMEA_QUEUE_DELAY 1000  // # of msecs to wait before sneding queued NMEA messages,

// sync word for AIS - only used for test
#define AIS_SYNC_WORD		0x7e

// parameters for package detection
#define RX_CRC 0xf0b8 // constant value for CRC for all packets. (includes the transmitted CRC in the  crc calc.);
// Some AIS messages can occupy 5 time slots. Nothing we care about exceeds 2 slots (2x256).
#define MAX_AIS_DATA_BITS (168 + (4 * 256)) // max poss. # bits in data section of packet. Up to 5 slots can 
                                            // be used for a single data transfer spec: A2-3.2.2.11 
                                            // Long transmission packets
#define MAX_AIS_DATA_BYTES ((MAX_AIS_DATA_BITS / 8) + 2) // max poss. # bytes from the data section of packet + 2crc

#define PKT_OVERHEAD (8 + 16) // chan + crc bit count in packet

#define NETWORK_TIMEOUT 20    // # of 250mS to wait for a user network connection

#define GPS_TEST_MSG_TIME_MS 1000   // millis delay between GPS test messages to emulate a real AIS xmtr should always be 1000msec!!

// radio
// 2250 slots per minute min. = 30mS per slot.  We wait for 4 seconds before swapping channels 
#define PH_CHAN_TIMEOUT	24 + 8   // 1-65535 - # of 104uS bit periods to wait for preamble+flag before swapping channel
#define PH_INVALID_RESTART_HOP_THRESHOLD 4 // require several invalid packet restarts before hopping a single radio
#define RADIO_RSSI_TO_DBM(val) (((int) val >> 1) - 0x40 - 70)
#define RADIO_DBM_TO_RSSI(val) ((val + 70 + 0x40) << 1)
#define DBM_CHECK_TIME 500 // # msecs between rssi checks
#define MAX_CTS_WAIT 500 // max time to wait for CTS msecs
#define STARTEND_FLAG 0x7e // start/end flag for AIS packets

// LED helpers for debugging
#define LED_ON		  gpio_set_level(LED, HIGH);
#define LED_OFF		  gpio_set_level(LED, LOW);
#define LED_TOGGLE  gpio_set_level(LED, !gpio_get_level(LED));

#define FLASH_RATE 500

#define   DEV32 0
#define   D1MINI 1
#define   S2MINI 2
#define   S3DEV 3

#if (BOARDTYPE==DEV32)

  const gpio_num_t LED = gpio_num_t(2);
  
  // Radio SPI bus
  const int SEL0_PIN = GPIO_NUM_21;       // blu nSEL active low enablea radio0 on SPI bus
  const int SEL1_PIN = GPIO_NUM_19;        // nSEL active low enables radio1 on SPI bus
  const int SDO_PIN = GPIO_NUM_18;        // ylw MISO (master in slave out)
  const int SDI_PIN = GPIO_NUM_5;        // grn MOSI (master out slave in)
  const int SCLK_PIN = GPIO_NUM_17;       // ora SCK (serial clock)
  
  // Radio shutdown pin - active high to shutdown both radios, low to enable
  const int SDN_PIN = 16;        // wh radio SDN (shutdown if hi - always low!)
  
  // defined in Radio config file - RF_GPIO_PIN_CFG
  const gpio_num_t CLOCK0_PIN = GPIO_NUM_15;  // grey: radio0 GPIO0 - data clk
  const gpio_num_t DATA0_PIN = GPIO_NUM_8;   // purple: radio0 GPIO1 radio data received - sample on RISING edge of clock
  const gpio_num_t CLOCK1_PIN = GPIO_NUM_7;  // radio1 GPIO0 - data clk
  const gpio_num_t DATA1_PIN = GPIO_NUM_6;   // radio1 GPIO1 radio data received - sample on RISING edge of clock

  // NMEA serial input port Serial1
  #define SERIAL1_TXPIN 0    // not connected/used must be low to enter flash mode on esp32
  #define SERIAL1_RXPIN 14   // used to recv NMEA GPS data 

  //  NMEA2000CAN bus
  //#define ESP32_CAN_TX_PIN GPIO_NUM_14
  //#define ESP32_CAN_RX_PIN GPIO_NUM_27

  // I2C bus
  #define I2C_SCL GPIO_NUM_26
  #define I2C_SDA GPIO_NUM_25

#elif BOARDTYPE == S2MINI          // WeMOS S2 mini

  const gpio_num_t LED = GPIO_NUM_2;
  // const int audio = GPIO_NUM_26;  // warning buzzer/tone DAC output
/* spare IO:
  35 io
  33 inp
*/
  // Radio SPI bus
  const gpio_num_t SEL0_PIN = GPIO_NUM_17;       // blu nSEL active low enablea radio0 on SPI bus
  const gpio_num_t SEL1_PIN = GPIO_NUM_16;        // nSEL active low enables radio1 on SPI bus
  const gpio_num_t SDO_PIN = GPIO_NUM_8;        // ylw MISO (master in slave out)
  const gpio_num_t SDI_PIN = GPIO_NUM_6;        // grn MOSI (master out slave in)
  const gpio_num_t SCLK_PIN = GPIO_NUM_10;       // ora SCK (serial clock)
  
  // Radio shutdown pin - active high to shutdown both radios, low to enable
  const gpio_num_t SDN_PIN = GPIO_NUM_21;        // wh radio SDN (shutdown if hi - always low!)
  
  // defined in Radio config file - RF_GPIO_PIN_CFG
  const gpio_num_t CLOCK0_PIN = GPIO_NUM_36;  // grey: radio0 GPIO0 - data clk
  const gpio_num_t DATA0_PIN = GPIO_NUM_34;   // purple: radio0 GPIO1 radio data received - sample on RISING edge of clock
  const gpio_num_t CLOCK1_PIN = GPIO_NUM_35;  // radio1 GPIO0 - data clk
  const gpio_num_t DATA1_PIN = GPIO_NUM_33;   // radio1 GPIO1 radio data received - sample on RISING edge of clock

  // NMEA serial input port Serial1
  const gpio_num_t SERIAL1_TXPIN = GPIO_NUM_0;    // not connected/used must be low to enter flash mode on esp32
  const gpio_num_t SERIAL1_RXPIN = GPIO_NUM_11;   // used to recv NMEA GPS data 

  // NMEA2000 CAN bus
  //#define ESP32_CAN_TX_PIN GPIO_NUM_4
  //#define ESP32_CAN_RX_PIN GPIO_NUM_7

  // I2C bus
  const gpio_num_t I2C_SCL = GPIO_NUM_37;
  const gpio_num_t I2C_SDA = GPIO_NUM_9;

#elif BOARDTYPE == D1MINI          // WeMOS D1 mini ESP32

  const gpio_num_t LED = GPIO_NUM_2;
  // const gpio_num_t audio = gpio_num_t(26);  // warning buzzer/tone DAC output
/* spare IO:
  35 io
  33 inp
*/
  // Radio SPI bus
  const gpio_num_t SEL0_PIN = GPIO_NUM_16;       // blu nSEL active low enablea radio0 on SPI bus
  const gpio_num_t SEL1_PIN = GPIO_NUM_4;        // nSEL active low enables radio1 on SPI bus
  const gpio_num_t SDO_PIN = GPIO_NUM_19;        // ylw MISO (master in slave out)
  const gpio_num_t SDI_PIN = GPIO_NUM_18;        // grn MOSI (master out slave in)
  const gpio_num_t SCLK_PIN = GPIO_NUM_23;       // ora SCK (serial clock)
  
  // Radio shutdown pin - active high to shutdown both radios, low to enable
  const gpio_num_t SDN_PIN = GPIO_NUM_17;        // wh radio SDN (shutdown if hi - always low!)
  
  // defined in Radio config file - RF_GPIO_PIN_CFG
  const gpio_num_t CLOCK0_PIN = GPIO_NUM_22;  // grey: radio0 GPIO0 - data clk
  const gpio_num_t DATA0_PIN = GPIO_NUM_21;   // purple: radio0 GPIO1 radio data received - sample on RISING edge of clock
  const gpio_num_t CLOCK1_PIN = GPIO_NUM_25;  // radio1 GPIO0 - data clk
  const gpio_num_t DATA1_PIN = GPIO_NUM_32;   // radio1 GPIO1 radio data received - sample on RISING edge of clock

  // NMEA serial input port Serial1
  const gpio_num_t SERIAL1_TXPIN = GPIO_NUM_0;    // not connected/used must be low to enter flash mode on esp32
  const gpio_num_t SERIAL1_RXPIN = GPIO_NUM_34;   // used to recv NMEA GPS data 

  // NMEA2000 CAN bus (n/a on S2!)
  //#define ESP32_CAN_TX_PIN GPIO_NUM_26
  //#define ESP32_CAN_RX_PIN GPIO_NUM_35

  // I2C bus
  const gpio_num_t I2C_SCL = GPIO_NUM_27;
  const gpio_num_t I2C_SDA = GPIO_NUM_33;

#elif BOARDTYPE == S3DEV

  const gpio_num_t LED = gpio_num_t(2);
  
  // Radio SPI bus
  const int SEL0_PIN = GPIO_NUM_21;       // blu nSEL active low enablea radio0 on SPI bus
  const int SEL1_PIN = GPIO_NUM_19;        // nSEL active low enables radio1 on SPI bus
  const int SDO_PIN = GPIO_NUM_18;        // ylw MISO (master in slave out)
  const int SDI_PIN = GPIO_NUM_5;        // grn MOSI (master out slave in)
  const int SCLK_PIN = GPIO_NUM_17;       // ora SCK (serial clock)
  
  // Radio shutdown pin - active high to shutdown both radios, low to enable
  const int SDN_PIN = 16;        // wh radio SDN (shutdown if hi - always low!)
  
  // defined in Radio config file - RF_GPIO_PIN_CFG
  const gpio_num_t CLOCK0_PIN = GPIO_NUM_15;  // grey: radio0 GPIO0 - data clk
  const gpio_num_t DATA0_PIN = GPIO_NUM_8;   // purple: radio0 GPIO1 radio data received - sample on RISING edge of clock
  const gpio_num_t CLOCK1_PIN = GPIO_NUM_7;  // radio1 GPIO0 - data clk
  const gpio_num_t DATA1_PIN = GPIO_NUM_6;   // radio1 GPIO1 radio data received - sample on RISING edge of clock

  // NMEA serial input port Serial1
  #define SERIAL1_TXPIN 0    // not connected/used must be low to enter flash mode on esp32
  #define SERIAL1_RXPIN 14   // used to recv NMEA GPS data 

  // NMEA2000 CAN bus
  //#define ESP32_CAN_TX_PIN GPIO_NUM_14
  //#define ESP32_CAN_RX_PIN GPIO_NUM_27

  // I2C bus
  #define I2C_SCL GPIO_NUM_26
  #define I2C_SDA GPIO_NUM_25

#else
  #error "Unsupported ESP32 type! Please define TYPE as D1MINI for WeMos D1 Mini 32 or DEV32 for ESP32 devkit in platformio.ini"
#endif

// AIS type5 vessel data
struct type5_t {
  uint32_t IMO;
//  char * callsign[5 + 1];
  char * callsign; // 5 chrs
  char * name; // 20 chr name
  uint8_t type;
  uint16_t toBow; // metres
  uint16_t toStern;
  uint8_t toPort;
  uint8_t toStbd;
  uint8_t ETA_MM; // ETA month 1-12
  uint8_t ETA_dd; // day 1-31
  uint8_t ETA_hh;  // hour 0-23
  uint8_t ETA_mm; // minute 0-59
  uint8_t draught; // metres * 10
  char * dest; // 20chr destination
};

struct vessel_t {
  const uint32_t mmsiSecs; // mmmsi# OR, for our vessel, # seconds to output GPS updates for
  double lat; // curr posn in deg
  double lng;
  const double latStart; // deg
  const double lngStart; // deg
  const float cog; // deg
  const float sog; // knots
  const type5_t * type5ptr; // ptr to Type5 data for vessel - nullptr = none
};

const char nmea_hex[] = { '0', '1', '2', '3',		// lookup table for hex conversion of CRC
						  '4', '5', '6', '7',
						  '8', '9', 'A', 'B',
						  'C', 'D', 'E', 'F' };


#endif
