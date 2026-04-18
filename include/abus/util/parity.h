#ifndef ABUS_UTIL_PARITY_H
#define ABUS_UTIL_PARITY_H

#include <stdint.h>
#include <stdbool.h>

/* MIL-STD-1553 uses odd parity on the 16-bit payload.
 * Returns the parity bit (0 or 1) such that the total number of 1s in
 * (payload || parity_bit) is odd. */
unsigned abus_parity_odd16(uint16_t payload);

/* Returns true if (payload, parity) satisfies the odd-parity invariant. */
bool abus_parity_check_odd16(uint16_t payload, unsigned parity_bit);

#endif
