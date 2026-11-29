/*
 * Basic FIFO implementation
 * Author: Adrian Studer
 */

#ifndef FIFO_H_
#define FIFO_H_

#define FIFO_BUFFER_SIZE	1024		// size of FIFO in bytes (MUST BE 2^x) - max pkt size is MAX_AIS_DATA_BYTES (currently 149bytes)
#define FIFO_PACKETS			32			// max number of individual packets in FIFO (must be 2^x, should be approx. FIFO_BUFFER_SIZE/avg message size)
                                  // type 1-3 packets are 21 bytes + 1chan + 2xcrc = 24 bytes so we could fit 42!  Longest msg is type 26 -
                                  // up to 1065bits (133bytes).  

#if (FIFO_BUFFER_SIZE > 256)			// determine smallest data type required to hold FIFO pointers
  #define FIFO_PTR_TYPE	uint16_t	// 16 bit for FIFO larger than 256 bytes
#else
  #define FIFO_PTR_TYPE	uint8_t						// 8 bit for FIFO smaller than 256 bytes
#endif

#define FIFO_BUFFER_MASK (FIFO_BUFFER_SIZE - 1)		// mask for easy warping of buffer
#define FIFO_PACKET_MASK (FIFO_PACKETS - 1)			// mask for easy warping of packet table

void fifo_reset(void);					// reset FIFO, all unread data is lost

uint16_t fifo_get_packet(uint8_t radio);			// start reading packet from FIFO, returns size of packet, 0=no packet available
uint8_t fifo_read_bit(uint8_t radio, uint16_t bitPtr);
void fifo_remove_packet(uint8_t radio);			// remove packet from FIFO, advance to next slot
uint8_t fifo_read_outbyte(uint8_t radio, uint16_t byte_num);
void fifo_write_outbyte(uint8_t radio, uint16_t byte_num, uint8_t val);

#endif /* FIFO_H_ */
