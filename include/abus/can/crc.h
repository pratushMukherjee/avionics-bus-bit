#ifndef ABUS_CAN_CRC_H
#define ABUS_CAN_CRC_H

#include "abus/can/frame.h"
#include <stdint.h>

/* Compute CRC-15 (poly 0x4599, init 0x0000) over the fields participating in
 * the classical CAN CRC: SOF(0) | ID (11 or 11+18) | RTR | IDE | r0 | DLC(4) |
 * Data (0..64 bits). Bit-stuffing is NOT simulated. */
uint16_t can_crc15_for_frame(const can_frame_t* f);

#endif
