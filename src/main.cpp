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
 *  https://ttlappalainen.github.io/NMEA2000/index.html
 *  https://openships.ai/nmea-2000/navigation/
 * 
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
 * D1mini
 * RAM:   [==        ]  15.8% (used 51884 bytes from 327680 bytes)
 * Flash: [===       ]  33.0% (used 1037125 bytes from 3145728 bytes)
 *  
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
 */

#include <Arduino.h>
#include <inttypes.h>

#include "defines.h"
#include "config.h"
#include "radio.h"
#include "packet_handler.h"
#include "nmea.h"
#include "stats.h"
#include "webservers.h"
#include "serialcmds.h"

uint32_t flash = millis(); // led flasher
bool flagRestart = false;    // flag to restart if critical config parms changed

extern bool got2ndRadio;
extern Preferences config;
extern QueueHandle_t nmeaSentences;


void restart()
{
  if (config.getBool("DEBUG"))
    Serial.println("... Restarting ...\n");
  delay(1000);
  ESP.restart();
  while (1);
}

#define prefix "\nFATAL ERROR - "
void fatal_error(const char *err)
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

//=====================================================================

void setup() {
  Serial.begin(115200); // setup UART for default baud rate (NMEA & debug messages)
  uint32_t serialTimer = millis();
  while (!Serial && (millis() - serialTimer) < 2000);  //wait for 2secs for a serial connection being fully established
  delay(2000);

  // configure LED and turn it off, we'll use it for error and other stuff
  LED_OFF;
  gpio_set_direction(LED, GPIO_MODE_OUTPUT);

  // default log level is set in platformio.ini to 4 - DEBUG for both release and debug builds.
  // For the debug build we change it dynamically based on the config.DEBUG value ... BUT turn
  //  it off during setup().  A release build will not display any debug info.
  // CORE_DEBUG_LEVEL in platformio.ini over-rides any in-code log assignment!
  // esp_log_level_set("*", ESP_LOG_NONE); // turn off until setup completed 

  config_begin();     // start Preferences , load config info, setup serial baud & print config 
  nmea_init();        // setup NMEA input/output
  webServers_setup(); // WiFi & server startup
  ph_setup();         // setup packet handler, configure input pins, setup sync pattern matching, setup hop mode
  stats_setup();   // stats for msgs recd per minute

  if (config.getBool("TEST")) { // in test mode we don't use the radio, but simulate it
    radio_shutdown(); // put radios into shutdown to avoid damage when writing to jardware radio DATA_PINs
    // set DATA_PIN as an output so we can supply an NRZI bitstream to the packet handler
    digitalWrite(DATA0_PIN, LOW);
    pinMode(DATA0_PIN, OUTPUT);
  } else {
    // setup radio
    radio_setup(); // setup both radios - detects 2nd radio
  }

  ph_start(0);      // start packet receiving radio0 (and radio1 if present)
  if (got2ndRadio) ph_start(1);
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

