#ifndef ABUS_1553_RT_H
#define ABUS_1553_RT_H

#include "abus/1553/word.h"
#include "abus/1553/command.h"
#include "abus/1553/status.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define MIL1553_RT_SUBADDR_COUNT 32u
#define MIL1553_RT_BUFFER_SIZE   32u /* per subaddress */

typedef struct {
    uint16_t buffer[MIL1553_RT_BUFFER_SIZE];
    size_t   count;
} mil1553_rt_subaddr_t;

typedef struct {
    unsigned              rt_addr; /* 0..30 (31 is broadcast, not assignable) */
    bool                  online;
    unsigned              timeout_us; /* simulated response time budget */
    mil1553_rt_subaddr_t  subaddrs[MIL1553_RT_SUBADDR_COUNT];
    bool                  service_request;
    bool                  busy;
    bool                  subsystem_flag;
    bool                  terminal_flag;
    unsigned              messages_received;
    unsigned              messages_transmitted;
} mil1553_rt_t;

void mil1553_rt_init(mil1553_rt_t* rt, unsigned rt_addr);

/* Returns true if this RT should respond to the given command (by address
 * or broadcast) and the RT is online. */
bool mil1553_rt_should_respond(const mil1553_rt_t* rt, const mil1553_command_t* cmd);

/* Process a receive command with trailing data words: copy into subaddress
 * buffer, return status word. out_status receives the populated status. */
bool mil1553_rt_handle_receive(mil1553_rt_t*           rt,
                               const mil1553_command_t* cmd,
                               const mil1553_word_t*    data_words,
                               size_t                   n_data,
                               mil1553_status_t*        out_status);

/* Process a transmit command: fill out_data with n_expected data words from
 * subaddress buffer, and return status word. */
bool mil1553_rt_handle_transmit(mil1553_rt_t*           rt,
                                const mil1553_command_t* cmd,
                                mil1553_word_t*          out_data,
                                size_t                   out_capacity,
                                size_t*                  out_n,
                                mil1553_status_t*        out_status);

#endif
