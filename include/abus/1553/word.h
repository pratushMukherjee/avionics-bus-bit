#ifndef ABUS_1553_WORD_H
#define ABUS_1553_WORD_H

#include <stdint.h>
#include <stdbool.h>

/* MIL-STD-1553 word scope:
 *   3-bit sync | 16-bit payload | 1-bit parity = 20 bits per word.
 *
 * We DO NOT simulate Manchester line coding; we model words at the
 * (sync-type, payload, parity) tuple level. The sync pulse in real 1553 is a
 * wide pulse shape, not a bit pattern we transmit — we encode its semantics as
 * a two-value enum. */

typedef enum {
    MIL1553_SYNC_DATA    = 0, /* Data word sync (reversed: low-then-high) */
    MIL1553_SYNC_COMMAND = 1  /* Command/Status word sync (high-then-low) */
} mil1553_sync_t;

typedef struct {
    mil1553_sync_t sync;
    uint16_t       payload;      /* 16-bit payload */
    unsigned       parity;       /* 1-bit parity (odd over payload) */
    bool           timing_late;  /* BIT simulated timing violation flag */
} mil1553_word_t;

/* Build a word, computing parity automatically. */
mil1553_word_t mil1553_word_make(mil1553_sync_t sync, uint16_t payload);

/* Validate parity. Does not check sync semantics. */
bool mil1553_word_parity_ok(const mil1553_word_t* w);

#endif
