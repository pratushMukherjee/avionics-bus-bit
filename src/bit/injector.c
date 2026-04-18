#include "abus/bit/injector.h"
#include "abus/util/bitops.h"
#include <string.h>

void bit_rng_init(bit_rng_t* rng, uint32_t seed) {
    /* Avoid seeds that degenerate xorshift */
    rng->state = seed ? seed : 0xA5A5A5A5u;
}

uint32_t bit_rng_next(bit_rng_t* rng) {
    /* xorshift32 — simple, deterministic, good enough for test seeding. */
    uint32_t x = rng->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

unsigned bit_rng_range(bit_rng_t* rng, unsigned lo, unsigned hi) {
    if (hi <= lo) {
        return lo;
    }
    unsigned span = hi - lo + 1u;
    return lo + (bit_rng_next(rng) % span);
}

bool bit_inject_1553(mil1553_word_t* w, const bit_fault_spec_t* spec) {
    switch (spec->kind) {
    case BIT_FAULT_NONE:
        return true;
    case BIT_FAULT_BIT_FLIP: {
        unsigned pos = spec->position & 0xFu; /* 0..15 within 16-bit payload */
        w->payload = (uint16_t)(w->payload ^ (uint16_t)(1u << pos));
        return true;
    }
    case BIT_FAULT_PARITY_FLIP:
        w->parity = w->parity ? 0u : 1u;
        return true;
    case BIT_FAULT_CRC_CORRUPT:
        /* 1553 uses parity, not CRC — treat as parity flip for 1553 words. */
        w->parity = w->parity ? 0u : 1u;
        return true;
    case BIT_FAULT_TIMING_VIOLATION:
        w->timing_late = true;
        return true;
    }
    return false;
}

bool bit_inject_can(can_frame_t* f, const bit_fault_spec_t* spec) {
    switch (spec->kind) {
    case BIT_FAULT_NONE:
        return true;
    case BIT_FAULT_BIT_FLIP: {
        unsigned byte_idx = (spec->position >> 3) & 0x7u;
        unsigned bit_idx  = spec->position & 0x7u;
        if (byte_idx < f->dlc) {
            f->data[byte_idx] ^= (uint8_t)(1u << bit_idx);
        } else {
            /* Fall back to flipping the low bit of byte 0 if out of range. */
            if (f->dlc > 0u) {
                f->data[0] ^= 1u;
            }
        }
        return true;
    }
    case BIT_FAULT_PARITY_FLIP:
        /* CAN has no parity bit — treat as CRC corruption. */
        f->crc ^= 1u;
        return true;
    case BIT_FAULT_CRC_CORRUPT: {
        uint32_t m = spec->mask ? spec->mask : 0x7FFFu;
        f->crc = (uint16_t)((f->crc ^ (uint16_t)m) & 0x7FFFu);
        return true;
    }
    case BIT_FAULT_TIMING_VIOLATION:
        f->timing_late = true;
        return true;
    }
    return false;
}
