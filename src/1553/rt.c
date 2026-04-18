#include "abus/1553/rt.h"
#include <string.h>

void mil1553_rt_init(mil1553_rt_t* rt, unsigned rt_addr) {
    memset(rt, 0, sizeof(*rt));
    rt->rt_addr    = rt_addr;
    rt->online     = true;
    rt->timeout_us = 12u; /* nominal 1553 response budget */
}

bool mil1553_rt_should_respond(const mil1553_rt_t* rt, const mil1553_command_t* cmd) {
    if (!rt->online) {
        return false;
    }
    if (cmd->rt_addr == rt->rt_addr) {
        return true;
    }
    if (cmd->rt_addr == MIL1553_BROADCAST_ADDR) {
        /* Broadcast transmit is illegal in 1553; only receive/mode. */
        if (cmd->tr == 1u && !mil1553_command_is_mode(cmd)) {
            return false;
        }
        return true;
    }
    return false;
}

static void fill_status_from_rt(const mil1553_rt_t*     rt,
                                const mil1553_command_t* cmd,
                                mil1553_status_t*        out) {
    memset(out, 0, sizeof(*out));
    out->rt_addr                = rt->rt_addr;
    out->service_request        = rt->service_request;
    out->busy                   = rt->busy;
    out->subsystem_flag         = rt->subsystem_flag;
    out->terminal_flag          = rt->terminal_flag;
    out->broadcast_cmd_received = (cmd->rt_addr == MIL1553_BROADCAST_ADDR);
}

bool mil1553_rt_handle_receive(mil1553_rt_t*           rt,
                               const mil1553_command_t* cmd,
                               const mil1553_word_t*    data_words,
                               size_t                   n_data,
                               mil1553_status_t*        out_status) {
    fill_status_from_rt(rt, cmd, out_status);
    if (cmd->subaddr >= MIL1553_RT_SUBADDR_COUNT) {
        out_status->message_error = true;
        return false;
    }
    /* Validate parity on each incoming word. */
    for (size_t i = 0; i < n_data; ++i) {
        if (!mil1553_word_parity_ok(&data_words[i])) {
            out_status->message_error = true;
            return false;
        }
        if (data_words[i].timing_late) {
            out_status->message_error = true;
            return false;
        }
    }
    /* Non-mode-code receive: copy into subaddress buffer. */
    if (!mil1553_command_is_mode(cmd)) {
        mil1553_rt_subaddr_t* sa = &rt->subaddrs[cmd->subaddr];
        size_t to_copy = n_data < MIL1553_RT_BUFFER_SIZE ? n_data : MIL1553_RT_BUFFER_SIZE;
        for (size_t i = 0; i < to_copy; ++i) {
            sa->buffer[i] = data_words[i].payload;
        }
        sa->count = to_copy;
    }
    rt->messages_received++;
    return true;
}

bool mil1553_rt_handle_transmit(mil1553_rt_t*           rt,
                                const mil1553_command_t* cmd,
                                mil1553_word_t*          out_data,
                                size_t                   out_capacity,
                                size_t*                  out_n,
                                mil1553_status_t*        out_status) {
    fill_status_from_rt(rt, cmd, out_status);
    *out_n = 0;
    if (cmd->subaddr >= MIL1553_RT_SUBADDR_COUNT) {
        out_status->message_error = true;
        return false;
    }
    if (mil1553_command_is_mode(cmd)) {
        /* Mode code transmit: respond with a single canned data word = 0. */
        if (out_capacity < 1u) {
            out_status->message_error = true;
            return false;
        }
        out_data[0] = mil1553_word_make(MIL1553_SYNC_DATA, 0x0000u);
        *out_n      = 1;
        rt->messages_transmitted++;
        return true;
    }
    mil1553_rt_subaddr_t* sa = &rt->subaddrs[cmd->subaddr];
    size_t n_wanted = cmd->word_count;
    if (n_wanted > out_capacity || n_wanted > MIL1553_RT_BUFFER_SIZE) {
        out_status->message_error = true;
        return false;
    }
    for (size_t i = 0; i < n_wanted; ++i) {
        uint16_t v = (i < sa->count) ? sa->buffer[i] : 0x0000u;
        out_data[i] = mil1553_word_make(MIL1553_SYNC_DATA, v);
    }
    *out_n = n_wanted;
    rt->messages_transmitted++;
    return true;
}
