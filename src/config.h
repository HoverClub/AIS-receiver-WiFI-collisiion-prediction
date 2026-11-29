#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <inttypes.h>
#include <IPAddress.h>
#include "defines.h"
#include "Preferences.h"

void config_begin(); // init and load config from eeprom
void config_reset_to_defaults();
void printConfig();

#endif