/*
 * Basic FIFO packet buffer
  * Author: Adrian Studer
 */

#include <inttypes.h>
#include<Arduino.h>
#include "fifo.h"


volatile uint8_t fifo_buffer[2][FIFO_BUFFER_SIZE] = {0};				// buffer to hold packet data
volatile FIFO_PTR_TYPE fifo_packets[2][FIFO_PACKETS] = {0};			// table with start offsets of received packets

volatile uint8_t fifo_packet_in[2] = {0};				// table index of incoming packet
volatile uint8_t fifo_packet_out[2] = {0};			// table index of outgoing packet

#if defined(ARDUINO_ARCH_ESP32)
static portMUX_TYPE fifo_lock = portMUX_INITIALIZER_UNLOCKED;
#define FIFO_LOCK() portENTER_CRITICAL_ISR(&fifo_lock)
#define FIFO_UNLOCK() portEXIT_CRITICAL_ISR(&fifo_lock)
#else
#define FIFO_LOCK() noInterrupts()
#define FIFO_UNLOCK() interrupts()
#endif

void fifo_reset(void)
{
	FIFO_LOCK();
	// reset FIFO
	fifo_packet_in[0] = 0;
	fifo_packet_out[0] = 0;
	fifo_packets[0][0] = 0;							// ensure valid entry for first packet
	fifo_packet_in[1] = 0;
	fifo_packet_out[1] = 0;
	fifo_packets[1][0] = 0;							// ensure valid entry for first packet
	FIFO_UNLOCK();
}

// return # of bits in current fifo_packet_out packet
// incl channel & crc but NOT the bit count at the end!
uint16_t fifo_get_packet(uint8_t radio)
{
	FIFO_LOCK();
	// if available, initiate reading from packet from FIFO
	if (fifo_packet_in[radio] == fifo_packet_out[radio])			// if no packets are in FIFO
	{
		FIFO_UNLOCK();
		return 0;									// return 0
	}

	// get the # of bits in the packet
  FIFO_PTR_TYPE next_packet = (fifo_packet_out[radio] + 1) & FIFO_PACKET_MASK;
  // get bit count from last two bytes in packet
  uint16_t packet_bitsize = (fifo_buffer[radio][(fifo_packets[radio][next_packet] - 2) & FIFO_BUFFER_MASK] << 8) + fifo_buffer[radio][(fifo_packets[radio][next_packet] - 1) & FIFO_BUFFER_MASK]; 
  FIFO_UNLOCK();
	return packet_bitsize;
}

uint8_t fifo_read_bit(uint8_t radio, uint16_t bitPtr) {
	FIFO_LOCK();
  uint8_t result = bitRead(fifo_buffer[radio][(fifo_packets[radio][fifo_packet_out[radio]] + (bitPtr / 8)) & FIFO_BUFFER_MASK], bitPtr & 0x0007);
	FIFO_UNLOCK();
	return result;
}

uint8_t fifo_read_outbyte(uint8_t radio, uint16_t byte_num) {
	FIFO_LOCK();
  uint8_t result = fifo_buffer[radio][(fifo_packets[radio][fifo_packet_out[radio]] + byte_num) & FIFO_BUFFER_MASK];
	FIFO_UNLOCK();
	return result;
}

void fifo_write_outbyte(uint8_t radio, uint16_t byte_num, uint8_t val) {
	FIFO_LOCK();
  fifo_buffer[radio][(fifo_packets[radio][fifo_packet_out[radio]] + byte_num) & FIFO_BUFFER_MASK] = val;
	FIFO_UNLOCK();
}

void fifo_remove_packet(uint8_t radio) {
	FIFO_LOCK();
	// remove packet from FIFO, advance to next slot
	if(fifo_packet_in[radio] != fifo_packet_out[radio])			// but only do so, if there's actually a packet available
		fifo_packet_out[radio] = (fifo_packet_out[radio] + 1) & FIFO_PACKET_MASK;
	FIFO_UNLOCK();
}
