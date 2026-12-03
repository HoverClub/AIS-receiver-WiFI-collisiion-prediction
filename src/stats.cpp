
#include "stats.h"
#include "config.h"

extern Preferences config;

const uint8_t pktBufSize = 16;
uint32_t packetIntervals[2][pktBufSize] = {0}; // ring buffer of packet intervals must be ^2
const uint8_t idxMask = pktBufSize - 1; // mask for ring buffer index (must be 2^n - 1)
uint8_t lastPacketIdx[2] = {0};
uint8_t intervalCount[2] = {0};
uint32_t lastPacketTime[2] = {0};
bool hasLastPacket[2] = {false};

void stats_setup() {
  for (uint8_t radio = 0; radio < 2; radio++) {
    lastPacketIdx[radio] = 0;
    intervalCount[radio] = 0;
    lastPacketTime[radio] = 0;
    hasLastPacket[radio] = false;
    for (uint8_t i = 0; i < pktBufSize; i++) packetIntervals[radio][i] = 0;
  }
}

// Return packets per minute from the average time between receptions.
uint16_t stats_getPerMin(uint8_t radio) {
  if (intervalCount[radio] == 0) return 0;

  uint64_t total = 0;
  for (uint8_t i = 0; i < intervalCount[radio]; i++) {
    total += packetIntervals[radio][i];
  }
  uint64_t average = total / intervalCount[radio];
  if (average == 0) return 0;
  uint64_t rate = 60000 / average;
  return rate > UINT16_MAX ? UINT16_MAX : (uint16_t)rate; 

}

void stats_addStat(uint8_t radio) {
  uint32_t now = millis();
  if (hasLastPacket[radio]) {
    packetIntervals[radio][lastPacketIdx[radio]] = now - lastPacketTime[radio];
    lastPacketIdx[radio] = (lastPacketIdx[radio] + 1) & idxMask;
    if (intervalCount[radio] < pktBufSize) intervalCount[radio]++;
  } else {
    hasLastPacket[radio] = true;
  }
  lastPacketTime[radio] = now;
}

// output heap stats - watch lgstBlk for reduction in size over time!
void heapStats() {
  static uint32_t heapStatTimer = millis();

  if (config.getBool("DEBUG")) {
    if ((millis() - heapStatTimer) > HEAP_STAT_TIME) {
      heapStatTimer = millis();
      Serial.printf(">HeapFree:%u, minEver:%u, lgstBlk:%u, PSRAMfree:%lu\r\n", 
        xPortGetFreeHeapSize(), xPortGetMinimumEverFreeHeapSize(), 
        heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), 
  #ifdef BOARD_HAS_PSRAM
        ESP.getFreePsram()
  #else
        0
  #endif
      );
    }
  }
}