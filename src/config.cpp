#include "config.h"

// EEPROM address for config
#define CONFIG_EEPROM_START 0 // start address for config in EEPROM
Preferences config;
extern bool got2ndRadio;

// Function to print the current configuration
void printConfig() {
  Serial.printf("\nSYSTEM INFO :\n  CPU Rev: %d\n", ESP.getChipRevision());
  Serial.printf("  SDK Rev: %s\n", ESP.getSdkVersion());
  Serial.printf("  CPU Freq: %lu Mhz\n", ESP.getCpuFreqMHz());
#if BOARDTYPE!=S2MINI
  Serial.printf("  Program started on core %d\n", xPortGetCoreID());
#endif
  Serial.printf("  Program build date: %s %s\n", __DATE__, __TIME__);

#ifdef BOARD_HAS_PSRAM
  psramInit();
  Serial.printf("  PSRAM total: %u, free: %u\n", ESP.getPsramSize(), ESP.getFreePsram());
#endif
  Serial.printf("  Heap - size: %u, free:%u, minEver:%u, lgstFreeBlk:%lu\n\n", ESP.getHeapSize(), xPortGetFreeHeapSize(), xPortGetMinimumEverFreeHeapSize(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

  Serial.println("Configuration:");
  Serial.println("--------------");
  Serial.printf("  Network SSID: %s\n", config.getString("nSSID").c_str());
  Serial.printf("  Network Password: %s\n", config.getString("nPASSW").length() ? "[set]" : "[none]");
  Serial.printf("  NMEA IP Port: %lu\n", config.getUInt("NMEA_PORT"));
  Serial.printf("  NMEA USB/Serial baud: %lu\n", config.getUInt("NMEA_BAUD") * 100);
  Serial.printf("  NMEA Serial Input baud: %lu\n", config.getUInt("NMEAIN_BAUD") * 100);
  Serial.printf("  Access Point SSID: %s\n", config.getString("aSSID").c_str());
  Serial.printf("  Access Point Password: %s\n", config.getString("aPASSW").length() ? "[set]" : "[none]");
  Serial.printf("  Access Point IP: %s\n", IPAddress(config.getUInt("aIP")).toString().c_str());
  Serial.printf("  Access Point Subnet: %s\n", IPAddress(config.getUInt("aSUBNET")).toString().c_str());
  Serial.printf("  Min. # of AIS message preamble bits to detect: %lu\n", config.getUInt("PREAMBLE"));
  if (!got2ndRadio) Serial.printf("  Single recvr channel mode: %c\n", config.getUInt("HOP") != HOP_AUTO ? (config.getUInt("HOP") + 'A') : 'X');
  Serial.printf("  Collision Map size (Nm) : %lu\n", config.getUInt("MAPSIZE"));
  Serial.printf("  CPA Closest Point of Approach warning distance (nautical miles) : %.1f\n", config.getFloat("CPA"));
  Serial.printf("  GPS mode : %s\n", config.getUInt("GPS") == 0 ? "disabled" : config.getUInt("GPS") == 1 ? "Onboard" : "Browser");
  Serial.printf("  Debug mode: %s\n", config.getBool("DEBUG") ? "ON" : "OFF");
  Serial.printf("  Simulation mode: %s\n", config.getBool("TEST") ? "ON" :"OFF");
}

void config_reset_to_defaults() {
  config.clear(); // remove all keys in the namespace to reset to default
  config.putString("nSSID", DEFAULT_SSID);
  config.putString("nPASSW", DEFAULT_PASSWORD);
  config.putString("aSSID", DEFAULT_AP_SSID);
  config.putString("aPASSW", DEFAULT_AP_PASSWORD);
  config.putUInt("aIP", uint32_t(DEFAULT_AP_IP));
  config.putUInt("aSUBNET", uint32_t(DEFAULT_AP_SUBNET));
  config.putUInt("NMEA_PORT", DEFAULT_NMEA_PORT);
  config.putUInt("NMEA_BAUD", DEFAULT_NMEA_BAUD);
  config.putUInt("NMEAIN_BAUD", DEFAULT_NMEAIN_BAUD);
  config.putUInt("PREAMBLE", DEFAULT_PREAMBLE_BITS);
  config.putUInt("HOP", DEFAULT_HOP);
  config.putFloat("CPA", DEFAULT_CPA);
  config.putUInt("MAPSIZE", DEFAULT_MAPSIZE);
  config.putBool("DEBUG", DEFAULT_DEBUG_MODE);
  config.putBool("TEST", DEFAULT_TEST_MODE);
  config.putUInt("GPS", DEFAULT_GPS_MODE);
}

// Function to initialize the configuration with default values
void config_begin() {

  config.begin("AISWIFI", false);   // open (or create and then open if it does not
                                  //  yet exist) the namespace "AISWIFI" in RW mode.

  if (!config.isKey("nSSID") || !config.isKey("aIP") || !config.isKey("aSUBNET")) {
    config_reset_to_defaults();
  }

  if (config.getString("aPASSW").length() == 0) {
    config.putString("aPASSW", DEFAULT_AP_PASSWORD);
  }

  // sanitize stale/garbage network settings if they look invalid
  IPAddress savedApIp = IPAddress(config.getUInt("aIP"));
  IPAddress savedSubnet = IPAddress(config.getUInt("aSUBNET"));
  if (savedApIp == IPAddress(0,0,0,0) || savedSubnet == IPAddress(0,0,0,0)) {
    config_reset_to_defaults();
  }

  // reset serial port to use config baud rate!
  Serial.begin(config.getUInt("NMEA_BAUD") * 100);
  delay(1000);
  #if BOARDTYPE == S2MINI
//    Serial.setDebugOutput(true); // Enable debug output
  #endif

  if (config.getBool("DEBUG")) printConfig(); // Print the loaded configuration
}
