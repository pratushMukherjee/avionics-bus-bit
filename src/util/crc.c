#include "abus/util/crc.h"

#define CRC15_POLY 0x4599u
#define CRC15_MASK 0x7FFFu /* 15-bit mask */

uint16_t abus_crc15_init(void) {
    return 0x0000u;
}

uint16_t abus_crc15_update_bit(uint16_t crc, unsigned bit) {
    /* Standard CAN CRC-15: XOR high bit of CRC with input bit, shift left, and
     * conditionally XOR polynomial. Keep result in low 15 bits. */
    unsigned crc_hi = ((uint32_t)crc >> 14) & 1u;
    unsigned do_xor = crc_hi ^ (bit & 1u);
    crc = (uint16_t)((crc << 1) & CRC15_MASK);
    if (do_xor) {
        crc ^= (uint16_t)(CRC15_POLY & CRC15_MASK);
    }
    return crc;
}

uint16_t abus_crc15_update_bits(uint16_t crc, uint32_t data, unsigned n_bits) {
    for (unsigned i = 0; i < n_bits; ++i) {
        unsigned shift = n_bits - 1u - i;
        unsigned bit = (unsigned)((data >> shift) & 1u);
        crc = abus_crc15_update_bit(crc, bit);
    }
    return crc;
}

uint16_t abus_crc15_final(uint16_t crc) {
    return (uint16_t)(crc & CRC15_MASK);
}

uint16_t abus_crc15_bytes(const uint8_t* buf, size_t nbytes) {
    uint16_t crc = abus_crc15_init();
    for (size_t i = 0; i < nbytes; ++i) {
        crc = abus_crc15_update_bits(crc, buf[i], 8u);
    }
    return abus_crc15_final(crc);
}

uint16_t abus_crc16_ccitt(const uint8_t* buf, size_t nbytes) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < nbytes; ++i) {
        crc ^= (uint16_t)((uint16_t)buf[i] << 8);
        for (unsigned b = 0; b < 8u; ++b) {
            if (crc & 0x8000u) {
                crc = (uint16_t)((crc << 1) ^ 0x1021u);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}
