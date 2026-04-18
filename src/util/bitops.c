#include "abus/util/bitops.h"

uint32_t abus_bits_get(uint32_t value, unsigned hi, unsigned lo) {
    unsigned width = hi - lo + 1u;
    uint32_t mask = (width >= 32u) ? 0xFFFFFFFFu : ((1u << width) - 1u);
    return (value >> lo) & mask;
}

uint32_t abus_bits_set(uint32_t dst, unsigned hi, unsigned lo, uint32_t field) {
    unsigned width = hi - lo + 1u;
    uint32_t mask = (width >= 32u) ? 0xFFFFFFFFu : ((1u << width) - 1u);
    dst &= ~(mask << lo);
    dst |= (field & mask) << lo;
    return dst;
}

unsigned abus_popcount32(uint32_t v) {
    v = v - ((v >> 1) & 0x55555555u);
    v = (v & 0x33333333u) + ((v >> 2) & 0x33333333u);
    v = (v + (v >> 4)) & 0x0F0F0F0Fu;
    return (unsigned)((v * 0x01010101u) >> 24);
}

uint32_t abus_bit_toggle(uint32_t v, unsigned pos) {
    return v ^ (1u << pos);
}
