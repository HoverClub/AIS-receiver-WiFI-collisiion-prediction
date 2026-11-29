#ifndef STATS_H
#define STATS_H

#include <Arduino.h>
#include <inttypes.h>
#include "defines.h"
#include "config.h"

void stats_setup();
void stats_addStat(uint8_t radio);
uint16_t stats_getPerMin(uint8_t radio);
void heapStats();

extern Preferences config;

#endif