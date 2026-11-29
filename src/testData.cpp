#include "testData.h"

/**
 * @brief AIS/GPS test data
 * 
 * When the device is in simulation/test mode GPS and AIS  sentences 
 * 'tracks' are generated for vessels and our location tracks.  
 * 
 * The vessels[] & vesselType5 tables contains AIS data for target vessels
 * and our[] for our GPS location.
 * 
*/

// https://coddepot.com/tools/aivdm-creator
// Each entries mmsi# must match the vessel mmsi that references it in vessels[]
const char * vesselType5[] {
  // mmsi 123456 cargo ship
  "5007R@02?=8h@4EH001@E=B1HE=<Dh0000000016;@N885b>0@D2DPAEDh0000000000000",
//  !AIVDM,2,1,5,A,5007R@01ljs4<58Lt01HE9V0h58LF1<PU00000165pL7;3<Vq=hDQ4RDj0BA,0*5C
//  !AIVDM,2,2,5,A,h0000000002,2*7B
  // mmsi 2345678 fishing boat
  "502?:kP2?=8hHU<Pl4q185Lr08t5@0000000000N1@5335b>0@D2DPAEDh0000000000000"
// !AIVDM,2,1,8,A,502?:kP2Fe3tHU<Q801185Lr0HU<PTpN08t5@00N1`4230FlQ3RCUQDPDPF@,0*6A
// !AIVDM,2,2,8,A,00000000002,2*2E"
};

type5_t vessel0 = {
  .IMO = 7654321,
  .callsign = (char *)"CARGO",
  .name = (char *)"VERY LARGE SHIP",
  .type = 70,
  .toBow = 47,
  .toStern = 28,
  .toPort = 7,
  .toStbd = 11,
  .ETA_MM = 12,
  .ETA_dd = 25,
  .ETA_hh = 06,
  .ETA_mm = 57,
  .draught = 55, // m * 10
  .dest = (char *)"ARDRISHAIG"
};
type5_t vessel1 = {
  .IMO = 9876543,
  .callsign = (char *)"FISHR",
  .name = (char *)"PRAWN FISHING BOAT",
  .type = 30,
  .toBow = 13,
  .toStern = 4,
  .toPort = 2,
  .toStbd = 3,
  .ETA_MM = 01,
  .ETA_dd = 13,
  .ETA_hh = 20,
  .ETA_mm = 33,
  .draught = 14,
  .dest = (char *)"INVERARAY"
};

const uint8_t numType5 = sizeof(vesselType5) / sizeof(vesselType5[0]);

// Test data used to generate AIS sentence tracks.  GPS sentences 
// plus AIS sentences for half of the vessels[] table are sent every 
// second with type5 messages added every 4 seconds.
// Vessels[] table should have an even number of vessel entries!
// Note max sog = 1022 (1023 = n/a)!
vessel_t vessels[] = {
  {
    .mmsiSecs = 123456u, 
    .lat = 0,
    .lng = 0,
    .latStart = 56.1006,
    .lngStart = -5.0129,
    .cog = 315.0,
    .sog = 102.2f,
    .type5ptr = &vessel0
  },
  {
    .mmsiSecs = 2345678, 
    .lat = 0,
    .lng = 0,
    .latStart = 56.15476,
    .lngStart = -5.2585,
    .cog = 130.0,
    .sog = 102.2f,
    .type5ptr = &vessel1
  },
  {
    .mmsiSecs = 3456789u, 
    .lat = 0,
    .lng = 0,
    .latStart = 56.15,
    .lngStart = -5.2585,
    .cog = 80.0,
    .sog = 102.2f,
    .type5ptr = nullptr
  },
    {
    .mmsiSecs = 4567890u, 
    .lat = 0,
    .lng = 0,
    .latStart = 56.15,
    .lngStart = -5.0129,
    .cog = 288.0,
    .sog = 102.2f,
    .type5ptr = nullptr
  }
};
const uint8_t numVessels = sizeof(vessels) / sizeof(vessels[0]);

// Test GPS position/course data for our vessel position
vessel_t our = {
    .mmsiSecs = 200, // # secs to generate GPS/AIS data for before looping back to the course start posn (latstart, etc.) again
    .lat = 0,
    .lng = 0,
    .latStart = 56.100583, // track start coords for this vessel
    .lngStart = -5.2585,
    .cog = 47.3,
    .sog = 194.5,
    .type5ptr = nullptr
  };
