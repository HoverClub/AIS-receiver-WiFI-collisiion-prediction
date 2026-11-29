/**
 *
 *      INSECURE WEBSOCKET VERSION
 *  Requires browser setting changes to work (Chrome and Firefox) - see README.MD for details
 * 
 *  @brief 
 *
 *  ESP32 dual AIS receiver with WiFi extensions. 
 * 
 * See README.MD
 * 
 * Features :
 * - CPU<->radio board connections simplified:
 *      - No IRQ pin (unused)
 *      - No CTS pin & replaced by SPI CMD_READ_CMD_BUFF command
 * - WiFi access point and local network support
 * - UDP and TCP NMEA AIS data broadcast
 * - Web page configuration with live AIS NMEA data display
 * - Two radio modules monitor both AIS channels simultaneously.  If only one module 
 *   installed then a channel hop counter swaps channel based on RF activity.
 * - Debug/test modes enabled via serial USB interface or Web page:
 * - Optimised packet handler.
 * - SSL (https://) connection to web page for secure configuration (uses self-signed certificate)
 *
 * NOTES:
 * 1. To view UDP broadcast on Linux: "nc -kluvw 1 -p 10110" Note that the timeout value is
 *    required as nc locks onto the IP/port from the 1st msg it receives.  The timeout needs
 *    to be less than the time between two AIS packets.
 *    To view TCP broadcast, "nc -v -n 10.1.1.1 10110" (assumming the AP IP address of this
 *    device is 10.1.1.1).  You can also view the UDP/TCP data using the local network IP address.
 * 2. To see the boot messages on the VS terminal with an ESP32-C3 it sometimes needs a double press
 *    on the reset button after a c/ret terminal input (double reset as the device appears on a
 *    different USB port after a reset and the terminal needs to find it again)
 * 3. Radio modules:
 *    Si4463 based - MUST BE 150MHz version with GPIO0 & GPIO1 exposed!
 *    eg. RF4463PRO-150
 *        RF4463F30
 *        https://www.nicerf.com/fsk-front-end-module/1w-rf-module-rf4463f30.html?utm_source=everythingRF
 * 4. If using the ESP32-S2 then it sometimes needs a double press on rst btn to get monitor to connect.
 * 5. Geolocation from Browser requires the user to allow geolocation AND requires setting changes on 
 *    Chrome/Firefox (not supported on other browsers atm) to workaround the geolocation API secure page req.
 *    
 *    Browser provides the position/course/speed to the ESP32 server (and for the collision map) using a websocket.  
 *    The server broadcasts it in NMEA format on UDP/TCP/Serial.  The client device requires GPS hardware (IP based
 *    geolocation isn't accurate enough).
 * 
 *    The ESP32 does support https but its flaky (only really supports one client and requires PSRAM). The
 *    ESP32-S2 is fast enough to handle the SSL handshake but the ESP32-C3 can only handle a single client and the 
 *    handshake takes several seconds.
 * 
 *    To allow geolocation on http pages in Chrome and Firefoxe
 *      Chrome: https://stackoverflow.com/questions/39366758/geolocation-without-ssl-connection
 *        chrome://flags/#unsafely-treat-insecure-origin-as-secure 
        Fireox enable Insecure Geolocation Globally via about:config
          Open Advanced Preferences. Type about:config into the Firefox address bar and press Enter, then click Accept the Risk and Continue.
          Create the Preference. Paste geo.security.allowinsecure into the search bar.
          Set Value to True. If the setting does not appear by default, select Boolean, click the + (Add) button, and make sure its value is set to true.
          Restart Firefox. Close and reopen the browser for the change to take effect. (Note: Remember to delete this setting or set it back to false when you finish testing, as it allows any HTTP site to request your location.)
 * 
 * 
 * TODO: 
 * 1. 
 * 2. To fix inaccurate/no GPS course values when stationary, add a filter to ignore course from GPS  
 *    when SOG < 0.5knots (or so).  Alternatively, include support for a BNO055 I2C compass module to provide a 
 *    true heading (BNO055 has auto calibration).  
 * 3. Add timestamp to AIS test data and to web display (last updated)
 * 4. NMEA0183 to NMEA2000 CAN output support. REquires decoding of all external (Serial1) and internannly generated
 *    (AIS, GPS, etc.) sentences to NMEA2000 PGNs.
 *  https://github.com/KimBP/VHFtoN2k/blob/master/VHFtoN2k/VHFtoN2k.ino
 *  https://github.com/AK-Homberger/NMEA2000-AIS-Gateway/blob/main/MyAISToN2k/MyAISToN2k.ino 
 *  https://github.com/AK-Homberger/NMEA2000WifiGateway-with-ESP32
 *  https://github.com/AndrasSzep/NMEA0183-to-NMEA2000/tree/master
 *  https://github.com/ttlappalainen/NMEA2000
 *  https://github.com/AK-Homberger/NMEA2000-AIS-Gateway
 *  https://github.com/ttlappalainen/NMEA2000_esp32
 *    
 *    https://gpsd.gitlab.io/gpsd/AIVDM.html#_types_1_2_and_3_position_report_class_a
 * 
 *
 * A version:
 * RAM:   [==        ]  15.9% (used 52028 bytes from 327680 bytes)
 * Flash: [===       ]  33.3% (used 1046545 bytes from 3145728 bytes) 
 * B version:
 * RAM:   [==        ]  15.8% (used 51676 bytes from 327680 bytes)
 * Flash: [===       ]  32.9% (used 1035513 bytes from 3145728 bytes)
 * C version:
 * RAM:   [==        ]  15.8% (used 51756 bytes from 327680 bytes)
 * Flash: [===       ]  33.0% (used 1036749 bytes from 3145728 bytes)

 * ESP32-S2
 * RAM:   [==        ]  17.9% (used 58704 bytes from 327680 bytes)
 * Flash: [===       ]  31.8% (used 999246 bytes from 3145728 bytes)
 * 
 * 
 * BUGS:
 *  1.
 * 
 * 
 *  Refs:
 *  https://gpsd.gitlab.io/gpsd/AIVDM.html
 *  https://github.com/AK-Homberger/NMEA2000-AIS-Gateway/blob/main/MyAISToN2k/MyAISToN2k.ino
 *  https://github.com/KimBP/AIS
 *  https://gpsd.gitlab.io/gpsd/AIVDM.html#_types_1_2_and_3_position_report_class_a
 *  https://github.com/hoeken/PsychicHTTP
 * 
 * 
 * 
 * AIS xmt Bit ordering and encoding
 * =================================
 * See ITU_R A2-3.3.7 for full description.
 * 
 * Packet Structure
 * ----------------
 * Payload - "139Lg1..."
 * bitstream (lhs bit is received first)
 * preamble:    010101010101010101010101 (max 24bits)
 * start flag:  01111110
 * payload:     00100000 01001100 00111010 00111101 00111000 000001001010000000011010111010001000111000010011000001011001100000001110111000010011011011111001000000000000000000000000000000000
 * crc:         00000010 01110100
 * end flag:    01111110
 * 
 * Payload decoding:
 * Bytes are bit-reversed before transmit - lsb first (de-reversed below!)
 *   byte1    byte2    byte3    byte4    byte5
 * 7------0 7------0 7------0 7------0 7------0
 * 00000100 00110010 01011100 10111100 00011100
 * extract/decode 6bit ascii bytes:
 * 5----0
 * 000001                                       = '1'
 *       00 0011                                = '3'
 *              0010 01                         = '9'
 *                     011100                   = 'L'
 *                            101111            = 'g'
 *                                  00 0001     = '1'
 * 
 */

#include <Arduino.h>
#include <inttypes.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "ESPmDNS.h"

#include "TinyGPS++.h"

#include "defines.h"
#include "config.h"
#include "radio.h"
#include "packet_handler.h"
#include "nmea.h"
#include "stats.h"
#include "config.h"
#include "webservers.h"
#include "serialcmds.h"

uint32_t flash = millis(); // led flasher
bool flagRestart = false;    // flag to restart if critical config parms changed

String errStr = ""; // error string from web page POST

extern const char* pBits[];
extern bool got2ndRadio;
extern Preferences config;
// copies of some config parms used in int handler
// can't call rpeferences from int handler!
extern volatile uint8_t ph_hop;
extern volatile bool ph_test;
extern volatile bool ph_debug;
extern volatile uint8_t ph_preamble;
extern TinyGPSPlus gps;
extern QueueHandle_t nmeaSentences;

#if defined(BOOT_DIAGNOSTICS)
  #define BOOT_LOG(message) Serial.printf("[boot] %s\n", message)
#else
  #define BOOT_LOG(message)
#endif

void restart()
{
  if (config.getBool("DEBUG"))
    Serial.println("... Restarting ...\n");
  delay(1000);
  ESP.restart();
  while (1);
}

#define prefix "\nFATAL ERROR - "
void fatal_error(char *err)
{
  String ferr = prefix + String(err);
  String json = "{\"status\":\"" + ferr + "\"}\n";
  while (1) {
    Serial.print(ferr);
    UDPsend(ferr.c_str());
    TCPsend(ferr.c_str());
    WSsend(json.c_str());
    for (int i = 0; i < 3000 / 125; i++) {
      yield();
      LED_TOGGLE;
      delay(125);
    }
  }
}

static void syncRuntimeConfig()
{
  ph_debug = config.getBool("DEBUG");
  ph_test = config.getBool("TEST");
  ph_hop = config.getUInt("HOP");
  ph_preamble = config.getUInt("PREAMBLE");
  ph_setup_sync();
}

static void initWiFi()
{
  errStr = ""; // remove any web errors after a restart!
  WiFi.setHostname("AISWIFI");
  WiFi.mode(WIFI_MODE_APSTA);
  IPAddress apIp = IPAddress(config.getUInt("aIP"));
  IPAddress apSubnet = IPAddress(config.getUInt("aSUBNET"));
  WiFi.softAPConfig(apIp, apIp, apSubnet);
  WiFi.softAP(config.getString("aSSID").c_str(), config.getString("aPASSW").c_str());
  // https://github.com/wellenvogel/esp32-nmea2000/commit/e2fdaf630f8249b5f030cf073750a322eec9dc40
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20); // limit AP bandwidth to 20MHz to avoid UDP packet loss on broadcast
  esp_wifi_set_ps(WIFI_PS_NONE); // disable power saving mode for AP & STA - otherwise we get dropped packets on the UDP broadcast!
  if (config.getBool("DEBUG"))
    Serial.printf("\n==================\nAIS v%s Startup\n==================\n\nActivating WiFi :\n  Access point %s started.\n", VERSION, config.getString("aSSID").c_str());

  // connect to users network if specified & avail.
  uint8_t timeout = 0; // default no network
  if (strlen(config.getString("nSSID").c_str())) {
    if (config.getBool("DEBUG"))
      Serial.printf("  Connecting to local network %s", config.getString("nSSID").c_str());
    timeout = NETWORK_TIMEOUT; // allow 5 seconds to connect to the local network
    WiFi.begin(config.getString("nSSID").c_str(), config.getString("nPASSW").c_str());
    while (timeout && WiFi.status() != WL_CONNECTED) {
      delay(250);
      if (config.getBool("DEBUG"))
        Serial.print(".");
      timeout--;
    }
    if (timeout) {
      if (config.getBool("DEBUG"))
        Serial.printf(" : IP is https://%s\n", WiFi.localIP().toString().c_str());
    } else {
      WiFi.disconnect();       // disconnect if we were unable to connect to the network
      WiFi.mode(WIFI_MODE_AP); // switch to Access Point mode only
      if (config.getBool("DEBUG"))
        Serial.print(" : unable to connect to local network, Access Point AISWIFI only.\n");
    }
  }

  // Start mDNS
  if (WiFi.status() == WL_CONNECTED) {
      if (!MDNS.begin(DNS_NAME))
      Serial.println("  Error setting up mDNS responder!");
    else {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("https", "tcp", 443);
      Serial.printf("  mDNS responder started. Access device at https://%s.local\n", DNS_NAME);
    }
  }

  if (config.getBool("DEBUG"))
    printNetInfo();
}

//=====================================================================

void setup() {
  Serial.begin(115200); // setup UART for default baud rate (NMEA & debug messages)
  while(!Serial);  //wait for a serial connection being fully established
  BOOT_LOG("serial ready");
  delay(2000);

  // default log level is set in platformio.ini to 4 - DEBUG for both release and debug builds.
  // For the debug build we change it dynamically based on the config.DEBUG value ... BUT turn
  //  it off during setup().  A release build will not display any debug info.
  // CORE_DEBUG_LEVEL in platformio.ini over-rides any in-code log assignment!
  // esp_log_level_set("*", ESP_LOG_NONE); // turn off until setup completed 

  BOOT_LOG("config begin");
  config_begin(); // start Preferences , load config info, setup serial baud & print config 
  BOOT_LOG("config ready");
  syncRuntimeConfig();

  BOOT_LOG("NMEA init");
  nmea_init(); // setup NMEA input/output
  BOOT_LOG("NMEA ready");

  // configure LED and turn it off, we'll use it for error and other stuff
  LED_OFF;
  gpio_set_direction(LED, GPIO_MODE_OUTPUT);

  BOOT_LOG("Wi-Fi init");
  initWiFi();
  BOOT_LOG("Wi-Fi ready");
  
  BOOT_LOG("web server start");
  webServersStart();
  BOOT_LOG("web server ready");

  BOOT_LOG("packet handler setup");
  ph_setup();
  BOOT_LOG("packet handler ready");

  if (config.getBool("TEST")) { // in test mode we don't use the radio, but simulate it
    radio_shutdown(); // put radios into shutdown to avoid damage when writing to radio DATA_PIN
    // set the DATA_PIN as an output so we can supply an NRZI bitstream to the packet handler
    digitalWrite(DATA0_PIN, LOW);
    pinMode(DATA0_PIN, OUTPUT);
  } else {
    // setup radio
    BOOT_LOG("radio setup");
    radio_setup(); // setup both radios - detects 2nd radio
    BOOT_LOG("radio ready");
  }

  BOOT_LOG("stats setup");
  stats_setup();   // stats for msgs recd per minute

  BOOT_LOG("radio receive start");
  ph_start(0);      // start packet receiving
  if (got2ndRadio) 
    ph_start(1);    // start packet receiving on 2nd radio1 if present
  BOOT_LOG("setup complete");


}

//=====================================================================

void loop() {

  serial_cmd_check(); // check USB serial for commands

  nmea_input();       // handle any nmea input on serial1

  if (flagRestart) 
    restart();        // restart ESP32 after a some config changes!

  ph_chk_hop();       // check if we need to hop channel (shutdown radio and swap to other chaneel and restsrat)
   
  ph_update_dbm();

  nmea_sendJsonData();  // process any radio packets and/or GPS data, send to websocket
  
  nmea_sendSentences(); // send any queued NMEA messages to UDP/TCP/Serial

  if (config.getBool("DEBUG"))
    heapStats();
}

//-----------------------------------------------------
