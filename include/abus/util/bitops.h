#ifndef ABUS_UTIL_BITOPS_H
#define ABUS_UTIL_BITOPS_H

#include <stdint.h>
#include <stddef.h>

/* Extract bits [hi:lo] (inclusive) from value. hi >= lo, both in [0, 31]. */
uint32_t abus_bits_get(uint32_t value, unsigned hi, unsigned lo);

/* Set bits [hi:lo] of dst to field (lower (hi-lo+1) bits). Returns new value. */
uint32_t abus_bits_set(uint32_t dst, unsigned hi, unsigned lo, uint32_t field);

/* Count set bits (population count) in a 32-bit value. */
unsigned abus_popcount32(uint32_t v);

/* Toggle a single bit. pos < 32. */
uint32_t abus_bit_toggle(uint32_t v, unsigned pos);

#endif
