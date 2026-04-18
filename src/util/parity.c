#include "abus/util/parity.h"
#include "abus/util/bitops.h"

unsigned abus_parity_odd16(uint16_t payload) {
    unsigned ones = abus_popcount32((uint32_t)payload);
    /* Odd parity: total (payload + parity) ones must be odd.
     * If ones is even, parity bit = 1. If odd, parity bit = 0. */
    return (ones & 1u) ? 0u : 1u;
}

bool abus_parity_check_odd16(uint16_t payload, unsigned parity_bit) {
    unsigned total = abus_popcount32((uint32_t)payload) + (parity_bit & 1u);
    return (total & 1u) == 1u;
}
