/*
 * AIS packet handler for MSP430 + Si4362
 * Author: Adrian Studer
 * License: CC BY-SA Creative Commons Attribution-ShareAlike
 *          https://creativecommons.org/licenses/by-sa/4.0/
 *          Please contact the author if you want to use this work in a closed-source project
 */

#ifndef PACKET_HANDLER_H_
#define PACKET_HANDLER_H_

// functions to manage packet handler operation
void ph_setup_sync(void);
void ph_setup(void);				// setup packet handler, e.g. configuring input pins
void ph_start(uint8_t radio);				// start receiving packages on radio n
void ph_stop(void);					// stop receiving packages
uint8_t processNRZIBit(uint8_t radio, uint8_t bit);	// process NRZI bit, returns NO_ACTION, RESTART_RX 
void ph_restart(uint8_t radio, uint8_t bit);

// packet handler errors - indices to strings in main.cpp ERR_MSG[]
enum PH_ERROR {
	PH_ERROR_NONE = 0,
	PH_ERROR_STUFFBIT,		// invalid stuff-bit
	PH_ERROR_NOEND,			  // no end flag after more than 1020 bits, message too long
	PH_ERROR_CRC,			    // CRC error
	PH_ERROR_RSSI_DROP,		// signal strength fell below threshold
  PH_NO_PACKET,
  PH_MISMATCH,		      // packet does not match expected type};
  PH_ERROR_HOP          // flag to swap channel in main loop!
};

void  ph_chk_hop();                 
uint8_t ph_get_radio_channel(void);	      // get current radio channel
int16_t ph_get_radio_dbm(uint8_t radio);	// get RSSI in dBm at last sync
void ph_update_dbm();

// functions to self-generate AIS data
void ph_send_vessels_ais();  // construct test type1 & 5AIS sentences and send to packet hander
void test_ph_send_packet(uint16_t len);	// send AIS packet in aisBits to packet handler

#endif /* PACKET_HANDLER_H_ */
