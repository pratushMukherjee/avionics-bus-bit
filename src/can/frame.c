#include "abus/can/frame.h"
#include "abus/can/crc.h"
#include <string.h>

void can_frame_encode(can_frame_t* f) {
    if (f->dlc > CAN_MAX_DLC) {
        f->dlc = CAN_MAX_DLC;
    }
    f->crc       = can_crc15_for_frame(f);
    f->crc_valid = true;
    f->timing_late = false;
}

void can_frame_validate(can_frame_t* f) {
    uint16_t expected = can_crc15_for_frame(f);
    f->crc_valid = (expected == (f->crc & 0x7FFFu));
}

static void put_bits(uint8_t* buf, size_t* bitpos, uint32_t data, unsigned n_bits) {
    for (unsigned i = 0; i < n_bits; ++i) {
        unsigned shift = n_bits - 1u - i;
        unsigned bit = (unsigned)((data >> shift) & 1u);
        size_t byte_index = (*bitpos) >> 3;
        size_t bit_index  = 7u - ((*bitpos) & 7u);
        if (bit) {
            buf[byte_index] = (uint8_t)(buf[byte_index] | (1u << bit_index));
        } else {
            buf[byte_index] = (uint8_t)(buf[byte_index] & ~(1u << bit_index));
        }
        (*bitpos)++;
    }
}

size_t can_frame_serialize_for_crc(const can_frame_t* f, uint8_t* out_bits, size_t out_cap) {
    memset(out_bits, 0, out_cap);
    size_t bitpos = 0;

    /* SOF */
    put_bits(out_bits, &bitpos, 0u, 1u);

    if (!f->extended) {
        put_bits(out_bits, &bitpos, f->id & 0x7FFu, 11u);
        put_bits(out_bits, &bitpos, f->rtr ? 1u : 0u, 1u);
        put_bits(out_bits, &bitpos, 0u, 1u); /* IDE */
        put_bits(out_bits, &bitpos, 0u, 1u); /* r0 */
    } else {
        uint32_t base_id = (f->id >> 18) & 0x7FFu;
        uint32_t ext_id  = f->id & 0x3FFFFu;
        put_bits(out_bits, &bitpos, base_id, 11u);
        put_bits(out_bits, &bitpos, 1u, 1u); /* SRR */
        put_bits(out_bits, &bitpos, 1u, 1u); /* IDE */
        put_bits(out_bits, &bitpos, ext_id, 18u);
        put_bits(out_bits, &bitpos, f->rtr ? 1u : 0u, 1u);
        put_bits(out_bits, &bitpos, 0u, 1u); /* r1 */
        put_bits(out_bits, &bitpos, 0u, 1u); /* r0 */
    }

    put_bits(out_bits, &bitpos, f->dlc & 0xFu, 4u);

    if (!f->rtr) {
        unsigned data_bytes = f->dlc > CAN_MAX_DLC ? CAN_MAX_DLC : f->dlc;
        for (unsigned i = 0; i < data_bytes; ++i) {
            put_bits(out_bits, &bitpos, f->data[i], 8u);
        }
    }

    /* silence unused-parameter in case out_cap small; we just assume caller sized right */
    (void)out_cap;
    return bitpos;
}
