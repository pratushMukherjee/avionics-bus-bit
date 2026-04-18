#ifndef ABUS_CAN_FRAME_H
#define ABUS_CAN_FRAME_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* CAN 2.0 data frame scope:
 *   - 2.0A: 11-bit identifier
 *   - 2.0B: 29-bit identifier (base 11 + extended 18)
 *   - DLC   0..8 (classical CAN; we don't model CAN-FD)
 *   - Optional RTR (remote transmission request) — no data payload when set
 *   - CRC-15 over SOF + ID + RTR + IDE + r0 + DLC + Data (bit-stuffing NOT
 *     simulated — documented scope limit).
 */

#define CAN_MAX_DLC 8u

typedef struct {
    uint32_t id;         /* 11 or 29 bits, right-justified */
    bool     extended;   /* IDE: true = 29-bit, false = 11-bit */
    bool     rtr;        /* Remote transmission request */
    uint8_t  dlc;        /* 0..8 */
    uint8_t  data[CAN_MAX_DLC];
    uint16_t crc;        /* 15-bit CRC computed at encode time */
    bool     crc_valid;  /* Set at encode; set by decode if CRC matches */
    bool     timing_late;
} can_frame_t;

/* Encode: populate crc, crc_valid=true, timing_late=false. */
void can_frame_encode(can_frame_t* f);

/* Decode: given raw field values, compute CRC and set crc_valid = (computed == crc). */
void can_frame_validate(can_frame_t* f);

/* Write the "header + data" bit stream used for CRC into out_bits as MSB-first
 * bits packed into a byte buffer. Returns number of bits written.
 * out_bits must have room for at least ceil((1+11+3+4+64+1)/8) = 11 bytes for
 * extended + data, 11 bytes max is enough. Use sizeof(buf)>=12 for safety. */
size_t can_frame_serialize_for_crc(const can_frame_t* f, uint8_t* out_bits, size_t out_cap);

#endif
