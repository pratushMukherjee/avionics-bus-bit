#ifndef ABUS_1553_BUS_H
#define ABUS_1553_BUS_H

#include "abus/1553/word.h"
#include "abus/1553/command.h"
#include "abus/1553/status.h"
#include "abus/1553/rt.h"
#include "abus/1553/monitor.h"
#include <stdbool.h>
#include <stddef.h>

#define MIL1553_BUS_MAX_RT 8u

typedef enum {
    MIL1553_TX_OK              = 0,
    MIL1553_TX_NO_RESPONDER    = 1,
    MIL1553_TX_PARITY_ERROR    = 2,
    MIL1553_TX_TIMING_VIOLATION = 3,
    MIL1553_TX_STATUS_FAULT    = 4
} mil1553_tx_result_t;

typedef struct {
    mil1553_rt_t*      rts[MIL1553_BUS_MAX_RT];
    size_t             n_rts;
    mil1553_monitor_t* monitor;
    unsigned           response_timeout_us;
    unsigned           transactions;
    unsigned           timeouts;
    unsigned           faults;
} mil1553_bus_t;

void mil1553_bus_init(mil1553_bus_t* bus);
bool mil1553_bus_attach_rt(mil1553_bus_t* bus, mil1553_rt_t* rt);
void mil1553_bus_attach_monitor(mil1553_bus_t* bus, mil1553_monitor_t* mon);

/* Bus controller: send a BC->RT receive transaction.
 * payload_words are sent after the command. */
mil1553_tx_result_t mil1553_bus_bc_to_rt(mil1553_bus_t*          bus,
                                         const mil1553_command_t* cmd,
                                         const mil1553_word_t*    payload,
                                         size_t                   n_payload,
                                         mil1553_status_t*        out_status);

/* Bus controller: send an RT->BC transmit command; receive data words. */
mil1553_tx_result_t mil1553_bus_rt_to_bc(mil1553_bus_t*          bus,
                                         const mil1553_command_t* cmd,
                                         mil1553_word_t*          out_data,
                                         size_t                   out_capacity,
                                         size_t*                  out_n_data,
                                         mil1553_status_t*        out_status);

#endif
