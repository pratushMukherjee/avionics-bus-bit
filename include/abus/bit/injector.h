#ifndef ABUS_BIT_INJECTOR_H
#define ABUS_BIT_INJECTOR_H

#include "abus/1553/word.h"
#include "abus/can/frame.h"
#include <stdint.h>
#include <stddef.h>

typedef enum {
    BIT_FAULT_NONE             = 0,
    BIT_FAULT_BIT_FLIP         = 1,
    BIT_FAULT_PARITY_FLIP      = 2,
    BIT_FAULT_CRC_CORRUPT      = 3,
    BIT_FAULT_TIMING_VIOLATION = 4
} bit_fault_kind_t;

typedef struct {
    bit_fault_kind_t kind;
    unsigned         position; /* meaningful for BIT_FLIP, 0..15 for 1553 payload or 0..63 for CAN data */
    uint32_t         mask;     /* CRC corrupt mask */
} bit_fault_spec_t;

/* Deterministic seeded RNG for scenarios that pick random positions. */
typedef struct {
    uint32_t state;
} bit_rng_t;

void     bit_rng_init(bit_rng_t* rng, uint32_t seed);
uint32_t bit_rng_next(bit_rng_t* rng);
unsigned bit_rng_range(bit_rng_t* rng, unsigned lo, unsigned hi);

/* Apply the fault to a 1553 word. Returns true if the fault was applicable. */
bool bit_inject_1553(mil1553_word_t* w, const bit_fault_spec_t* spec);

/* Apply the fault to a CAN frame. After mutation, call can_frame_validate on
 * the receiver side to detect the induced fault. */
bool bit_inject_can(can_frame_t* f, const bit_fault_spec_t* spec);

#endif
