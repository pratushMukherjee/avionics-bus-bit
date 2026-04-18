#ifndef ABUS_UTIL_CRC_H
#define ABUS_UTIL_CRC_H

#include <stdint.h>
#include <stddef.h>

/* CRC-15 for CAN bus (ISO 11898).
 *   Polynomial: 0x4599 (x^15 + x^14 + x^10 + x^8 + x^7 + x^4 + x^3 + 1)
 *   Initial value: 0x0000
 *   No reflection. No XOR-out.
 *
 * crc_init returns initial CRC state.
 * crc_update consumes one bit (0 or 1) MSB-first across the input stream.
 * crc_update_bits pushes the low (n_bits) of data (MSB-first: bit n_bits-1 first).
 * crc_final returns the 15-bit CRC value. */
uint16_t abus_crc15_init(void);
uint16_t abus_crc15_update_bit(uint16_t crc, unsigned bit);
uint16_t abus_crc15_update_bits(uint16_t crc, uint32_t data, unsigned n_bits);
uint16_t abus_crc15_final(uint16_t crc);

/* Convenience: CRC-15 over a byte buffer, MSB-first, bit-by-bit. */
uint16_t abus_crc15_bytes(const uint8_t* buf, size_t nbytes);

/* CRC-16-CCITT (poly 0x1021, init 0xFFFF, no reflection) — provided for
 * generic utility use / non-CAN payload checks. */
uint16_t abus_crc16_ccitt(const uint8_t* buf, size_t nbytes);

#endif
