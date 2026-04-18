#include "abus/1553/command.h"
#include "abus/util/bitops.h"
#include "abus/util/parity.h"

uint16_t mil1553_command_encode(const mil1553_command_t* cmd) {
    uint32_t p = 0;
    p = abus_bits_set(p, 15, 11, cmd->rt_addr & 0x1Fu);
    p = abus_bits_set(p, 10, 10, cmd->tr & 0x1u);
    p = abus_bits_set(p, 9, 5, cmd->subaddr & 0x1Fu);
    /* word count: 1..31 stored directly; 32 encoded as 0. */
    unsigned wc_field = (cmd->word_count == 32u) ? 0u : (cmd->word_count & 0x1Fu);
    p = abus_bits_set(p, 4, 0, wc_field);
    return (uint16_t)p;
}

mil1553_command_t mil1553_command_decode(uint16_t payload) {
    mil1553_command_t cmd;
    cmd.rt_addr = abus_bits_get(payload, 15, 11);
    cmd.tr      = abus_bits_get(payload, 10, 10);
    cmd.subaddr = abus_bits_get(payload, 9, 5);
    unsigned wc = abus_bits_get(payload, 4, 0);
    /* Only treat 0 as 32 for non-mode-code subaddresses (mode codes use
     * field 0..31 directly). */
    bool is_mode_sa = (cmd.subaddr == MIL1553_MODE_SUBADDR_A ||
                       cmd.subaddr == MIL1553_MODE_SUBADDR_B);
    cmd.word_count = (is_mode_sa || wc != 0u) ? wc : 32u;
    return cmd;
}

mil1553_word_t mil1553_command_to_word(const mil1553_command_t* cmd) {
    uint16_t payload = mil1553_command_encode(cmd);
    mil1553_word_t w;
    w.sync        = MIL1553_SYNC_COMMAND;
    w.payload     = payload;
    w.parity      = abus_parity_odd16(payload);
    w.timing_late = false;
    return w;
}

bool mil1553_command_is_mode(const mil1553_command_t* cmd) {
    return cmd->subaddr == MIL1553_MODE_SUBADDR_A ||
           cmd->subaddr == MIL1553_MODE_SUBADDR_B;
}

bool mil1553_command_is_broadcast(const mil1553_command_t* cmd) {
    return cmd->rt_addr == MIL1553_BROADCAST_ADDR;
}
