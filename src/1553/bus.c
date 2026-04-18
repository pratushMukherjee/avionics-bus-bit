#include "abus/1553/bus.h"
#include <string.h>

void mil1553_bus_init(mil1553_bus_t* bus) {
    memset(bus, 0, sizeof(*bus));
    bus->response_timeout_us = 14u;
}

bool mil1553_bus_attach_rt(mil1553_bus_t* bus, mil1553_rt_t* rt) {
    if (bus->n_rts >= MIL1553_BUS_MAX_RT) {
        return false;
    }
    bus->rts[bus->n_rts++] = rt;
    return true;
}

void mil1553_bus_attach_monitor(mil1553_bus_t* bus, mil1553_monitor_t* mon) {
    bus->monitor = mon;
}

static void bus_observe(mil1553_bus_t* bus, const mil1553_word_t* w) {
    if (bus->monitor) {
        mil1553_monitor_observe(bus->monitor, w);
    }
}

static mil1553_rt_t* find_primary_responder(mil1553_bus_t* bus,
                                            const mil1553_command_t* cmd) {
    for (size_t i = 0; i < bus->n_rts; ++i) {
        mil1553_rt_t* rt = bus->rts[i];
        if (rt && rt->online && rt->rt_addr == cmd->rt_addr) {
            return rt;
        }
    }
    return NULL;
}

mil1553_tx_result_t mil1553_bus_bc_to_rt(mil1553_bus_t*          bus,
                                         const mil1553_command_t* cmd,
                                         const mil1553_word_t*    payload,
                                         size_t                   n_payload,
                                         mil1553_status_t*        out_status) {
    bus->transactions++;

    mil1553_word_t cmd_word = mil1553_command_to_word(cmd);
    bus_observe(bus, &cmd_word);
    if (!mil1553_word_parity_ok(&cmd_word)) {
        bus->faults++;
        return MIL1553_TX_PARITY_ERROR;
    }

    for (size_t i = 0; i < n_payload; ++i) {
        bus_observe(bus, &payload[i]);
        if (!mil1553_word_parity_ok(&payload[i])) {
            bus->faults++;
            return MIL1553_TX_PARITY_ERROR;
        }
        if (payload[i].timing_late) {
            bus->faults++;
            return MIL1553_TX_TIMING_VIOLATION;
        }
    }

    bool any_responded = false;
    mil1553_status_t last_status;
    memset(&last_status, 0, sizeof(last_status));

    if (cmd->rt_addr == MIL1553_BROADCAST_ADDR) {
        /* Broadcast receive: every online RT handles, none responds with
         * status on the bus per standard, but we still collect a canonical
         * "ok" status for reporting. */
        for (size_t i = 0; i < bus->n_rts; ++i) {
            mil1553_rt_t* rt = bus->rts[i];
            if (!rt || !mil1553_rt_should_respond(rt, cmd)) {
                continue;
            }
            mil1553_status_t st;
            bool ok = mil1553_rt_handle_receive(rt, cmd, payload, n_payload, &st);
            any_responded = true;
            last_status   = st;
            if (!ok) {
                bus->faults++;
            }
        }
        if (!any_responded) {
            bus->timeouts++;
            return MIL1553_TX_NO_RESPONDER;
        }
        if (out_status) {
            *out_status = last_status;
        }
        return MIL1553_TX_OK;
    }

    mil1553_rt_t* rt = find_primary_responder(bus, cmd);
    if (!rt) {
        bus->timeouts++;
        return MIL1553_TX_NO_RESPONDER;
    }

    mil1553_status_t st;
    bool ok = mil1553_rt_handle_receive(rt, cmd, payload, n_payload, &st);
    mil1553_word_t status_word = mil1553_status_to_word(&st);
    bus_observe(bus, &status_word);
    if (out_status) {
        *out_status = st;
    }
    if (!ok || mil1553_status_has_fault(&st)) {
        bus->faults++;
        return MIL1553_TX_STATUS_FAULT;
    }
    return MIL1553_TX_OK;
}

mil1553_tx_result_t mil1553_bus_rt_to_bc(mil1553_bus_t*          bus,
                                         const mil1553_command_t* cmd,
                                         mil1553_word_t*          out_data,
                                         size_t                   out_capacity,
                                         size_t*                  out_n_data,
                                         mil1553_status_t*        out_status) {
    bus->transactions++;
    if (out_n_data) {
        *out_n_data = 0;
    }

    mil1553_word_t cmd_word = mil1553_command_to_word(cmd);
    bus_observe(bus, &cmd_word);

    /* Broadcast transmit is illegal per 1553 standard for non-mode-code. */
    if (cmd->rt_addr == MIL1553_BROADCAST_ADDR && !mil1553_command_is_mode(cmd)) {
        bus->faults++;
        return MIL1553_TX_STATUS_FAULT;
    }

    mil1553_rt_t* rt = find_primary_responder(bus, cmd);
    if (!rt) {
        bus->timeouts++;
        return MIL1553_TX_NO_RESPONDER;
    }

    mil1553_status_t st;
    size_t           n_data = 0;
    bool ok = mil1553_rt_handle_transmit(rt, cmd, out_data, out_capacity, &n_data, &st);

    mil1553_word_t status_word = mil1553_status_to_word(&st);
    bus_observe(bus, &status_word);
    for (size_t i = 0; i < n_data; ++i) {
        bus_observe(bus, &out_data[i]);
    }

    if (out_n_data) {
        *out_n_data = n_data;
    }
    if (out_status) {
        *out_status = st;
    }
    if (!ok || mil1553_status_has_fault(&st)) {
        bus->faults++;
        return MIL1553_TX_STATUS_FAULT;
    }
    return MIL1553_TX_OK;
}
