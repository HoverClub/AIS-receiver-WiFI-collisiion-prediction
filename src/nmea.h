/*
 * NMEA library. Encodes raw AIS data from FIFO and sends through UART
 * Author: Adrian Studer
 * License: CC BY-SA Creative Commons Attribution-ShareAlike
 *          https://creativecommons.org/licenses/by-sa/4.0/
 *          Please contact the author if you want to use this work in a closed-source project
 */


#ifndef NMEA_H_
#define NMEA_H_

void nmea_init();
void nmea_input();
void nmea_process_packet(uint8_t radio, uint16_t packet_size, String &json, uint8_t &vesselCount);			// create nmea sentences from current message in FIFO
void nmea_sendJsonData();
void nmea_sendSentences();
void updatePosition(vessel_t &vessel, uint32_t periodMs);
void resetPositions();

#endif /* NMEA_H_ */
