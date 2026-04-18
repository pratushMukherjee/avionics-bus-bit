#include "abus/can/crc.h"
#include "abus/util/crc.h"

uint16_t can_crc15_for_frame(const can_frame_t* f) {
    uint16_t crc = abus_crc15_init();

    /* SOF: 1 dominant bit = 0. */
    crc = abus_crc15_update_bit(crc, 0);

    if (!f->extended) {
        /* 2.0A: 11-bit ID | RTR | IDE(0) | r0(0) | DLC(4) */
        crc = abus_crc15_update_bits(crc, f->id & 0x7FFu, 11u);
        crc = abus_crc15_update_bit(crc, f->rtr ? 1u : 0u);
        crc = abus_crc15_update_bit(crc, 0u); /* IDE */
        crc = abus_crc15_update_bit(crc, 0u); /* r0 */
    } else {
        /* 2.0B: 11 base ID | SRR(1) | IDE(1) | 18 ext ID | RTR | r1(0) | r0(0) | DLC(4) */
        uint32_t base_id = (f->id >> 18) & 0x7FFu;
        uint32_t ext_id  = f->id & 0x3FFFFu;
        crc = abus_crc15_update_bits(crc, base_id, 11u);
        crc = abus_crc15_update_bit(crc, 1u); /* SRR recessive */
        crc = abus_crc15_update_bit(crc, 1u); /* IDE recessive */
        crc = abus_crc15_update_bits(crc, ext_id, 18u);
        crc = abus_crc15_update_bit(crc, f->rtr ? 1u : 0u);
        crc = abus_crc15_update_bit(crc, 0u); /* r1 */
        crc = abus_crc15_update_bit(crc, 0u); /* r0 */
    }

    crc = abus_crc15_update_bits(crc, f->dlc & 0xFu, 4u);

    if (!f->rtr) {
        unsigned data_bytes = f->dlc > CAN_MAX_DLC ? CAN_MAX_DLC : f->dlc;
        for (unsigned i = 0; i < data_bytes; ++i) {
            crc = abus_crc15_update_bits(crc, f->data[i], 8u);
        }
    }

    return abus_crc15_final(crc);
}
