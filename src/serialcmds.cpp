#include <Arduino.h>
#include <inttypes.h>
#include "serialcmds.h"
#include "config.h"
#include "WiFi.h"
#include "packet_handler.h"
#include "stats.h"  

extern Preferences config;
extern volatile uint8_t ph_hop;
extern volatile bool ph_test;
extern volatile bool ph_debug;
extern volatile uint8_t ph_preamble;
extern bool flagRestart;
extern bool got2ndRadio;


void printNetInfo()
{
  Serial.println("\nActive Networks");
  Serial.println("---------------");
  Serial.printf("  TCP AIS server is available on network %s at http://%s:%i\n", config.getString("aSSID").c_str(), WiFi.softAPIP().toString().c_str(), config.getUInt("NMEA_PORT"));
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("  ...and on %s at http://%s:%i\n", config.getString("nSSID").c_str(), WiFi.localIP().toString().c_str(), config.getUInt("NMEA_PORT"));
  Serial.printf("  UDP AIS server is broadcasting on port %i", config.getUInt("NMEA_PORT"));
  Serial.println(WiFi.status() == WL_CONNECTED ? " on both networks" : "");
}

void serial_cmd_check() {
  static char lastCmdChr = 0;
  static bool factoryReset = false;

  // check USB serial for commands
   if (Serial.available()) {
    char c = toupper(Serial.read()); // read it
    if (c == 0x0D || c == 0x0A) {
      if (lastCmdChr != 'F')
        factoryReset = false; // clear any 1st reset cmd

      if (lastCmdChr == '?') {
        Serial.println (R"rawliteral(COMMANDS
--------
  '?'   - show commands available and current settings
  'D'   - enable/disable debug messages via USB serial
  'T'   - enable/disable simulation mode (self generates test AIS radio messages)
  'R'   - Reset/restart the system
  '1-5' - Select # of preamble bits required for frame detection.
            1 = 4 bits
            2 = 8 bits
            3 = 16bits
            4 = 20 bits
            5 = 24 bits (not advised!)
  'A/B/X' - Single receiver fixed channel mode on A or B (X = auto hop).
  'F'   - Reset settings back to factory defaults.
  'P'   - Show message packets reception rate (packets per minute) for each channel
  'O/M/G' - GPS data source: 
            'O' - disabled, 
            'M' - From module via Serial1
            'G' - Geolocation data from web collision map page.
        )rawliteral");
        printConfig();
        printNetInfo();
      
      } else if (lastCmdChr == 'D') {
          config.putBool("DEBUG", !config.getBool("DEBUG")); // toggle test mode
          ph_debug = config.getBool("DEBUG"); // make copy for int handler
        Serial.printf("Debug mode %s\n", config.getBool("DEBUG") ? "enabled" : "disabled");
      
      } else if (lastCmdChr == 'T') {
        config.putBool("TEST", !config.getBool("TEST")); // toggle test mode
        ph_test = config.getBool("TEST"); // make copy for int handler
        Serial.printf("simulation mode %s\n", config.getBool("TEST") ? "enabled" : "disabled");
        flagRestart = true; // need to restart to change test mode
      
      } else if (lastCmdChr == 'R') {
        flagRestart = true;
        return; // to loop()

      } else if (!got2ndRadio && (lastCmdChr == 'A' || lastCmdChr == 'B' || lastCmdChr == 'X')) {
        config.putUInt("HOP", lastCmdChr == 'X' ? HOP_AUTO : lastCmdChr - 'A'); // channel mode
        ph_hop = config.getUInt("HOP"); // make copy for int handler
        Serial.printf("Single recvr channel mode %c\n", lastCmdChr);

      } else if (isDigit(lastCmdChr)) {
        uint8_t pre = (uint8_t)lastCmdChr - '0';
        if (pre > 0 && pre < 7) {
          config.putUInt("PREAMBLE", pre * 4); // convert to 4/8/12/16/20/24
          ph_preamble = pre * 4; // make copy for int handler
          ph_setup_sync();
          Serial.printf("Preamble detection bit count set to %i\n", config.getUInt("PREAMBLE"));
        } else
          Serial.println("Error - invalid preamble value (must be 1-5)");
      
      } else if (lastCmdChr == 'F') { // factory reset
        if (factoryReset) {
          config.remove("nSSID"); // next start will then re-init config to defaults
          Serial.println("Settings returned to factory default values");
          flagRestart = true;
          return;
        }
        factoryReset = true;
        Serial.println("Enter 'F'+return again to confirm factory reset (any other cmd to cancel).");
      
      } else if (lastCmdChr == 'P') { // stats
        Serial.printf("Packets per minute - channel A = %i (%idBm), channel B = %i (%idBm)\n", stats_getPerMin(0), ph_get_radio_dbm(0), stats_getPerMin(1), ph_get_radio_dbm(1));
  
      } else if (lastCmdChr == 'O' || lastCmdChr == 'M' || lastCmdChr == 'G') {
        if (lastCmdChr == 'O')
          config.putUInt("GPS", GPS_NONE);
        else if (lastCmdChr == 'M')
          config.putUInt("GPS", GPS_ONBD);
        else if (lastCmdChr == 'G')
          config.putUInt("GPS", GPS_WEB);
        Serial.printf("  GPS mode : %s\n", lastCmdChr == 'O' ? "disabled" : lastCmdChr == 'M' ? "Onboard" : "Browser");
      }
    } 
    lastCmdChr = c; // save last cmd character
  }
}
