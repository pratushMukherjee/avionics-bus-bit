#include "abus/1553/status.h"
#include "abus/util/bitops.h"
#include "abus/util/parity.h"

uint16_t mil1553_status_encode(const mil1553_status_t* st) {
    uint32_t p = 0;
    p = abus_bits_set(p, 15, 11, st->rt_addr & 0x1Fu);
    p = abus_bits_set(p, 10, 10, st->message_error ? 1u : 0u);
    p = abus_bits_set(p,  9,  9, st->instrumentation ? 1u : 0u);
    p = abus_bits_set(p,  8,  8, st->service_request ? 1u : 0u);
    /* 7:5 reserved = 0 */
    p = abus_bits_set(p,  4,  4, st->broadcast_cmd_received ? 1u : 0u);
    p = abus_bits_set(p,  3,  3, st->busy ? 1u : 0u);
    p = abus_bits_set(p,  2,  2, st->subsystem_flag ? 1u : 0u);
    p = abus_bits_set(p,  1,  1, st->dyn_bus_ctrl_accept ? 1u : 0u);
    p = abus_bits_set(p,  0,  0, st->terminal_flag ? 1u : 0u);
    return (uint16_t)p;
}

mil1553_status_t mil1553_status_decode(uint16_t payload) {
    mil1553_status_t st;
    st.rt_addr                = abus_bits_get(payload, 15, 11);
    st.message_error          = abus_bits_get(payload, 10, 10) != 0u;
    st.instrumentation        = abus_bits_get(payload,  9,  9) != 0u;
    st.service_request        = abus_bits_get(payload,  8,  8) != 0u;
    st.broadcast_cmd_received = abus_bits_get(payload,  4,  4) != 0u;
    st.busy                   = abus_bits_get(payload,  3,  3) != 0u;
    st.subsystem_flag         = abus_bits_get(payload,  2,  2) != 0u;
    st.dyn_bus_ctrl_accept    = abus_bits_get(payload,  1,  1) != 0u;
    st.terminal_flag          = abus_bits_get(payload,  0,  0) != 0u;
    return st;
}

mil1553_word_t mil1553_status_to_word(const mil1553_status_t* st) {
    uint16_t payload = mil1553_status_encode(st);
    mil1553_word_t w;
    w.sync        = MIL1553_SYNC_COMMAND;
    w.payload     = payload;
    w.parity      = abus_parity_odd16(payload);
    w.timing_late = false;
    return w;
}

bool mil1553_status_has_fault(const mil1553_status_t* st) {
    return st->message_error || st->busy || st->subsystem_flag || st->terminal_flag;
}
