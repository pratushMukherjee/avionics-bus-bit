#ifndef ABUS_1553_STATUS_H
#define ABUS_1553_STATUS_H

#include "abus/1553/word.h"
#include <stdint.h>
#include <stdbool.h>

/* MIL-STD-1553 status word layout (bits 15..0):
 *   [15:11] RT address          (5 bits)
 *   [10]    Message Error (ME)
 *   [9]     Instrumentation     (always 0 in status; 1 in vector)
 *   [8]     Service Request (SR)
 *   [7:5]   Reserved (must be zero)
 *   [4]     Broadcast Command Received (BCR)
 *   [3]     Busy
 *   [2]     Subsystem Flag (SSF)
 *   [1]     Dynamic Bus Control Acceptance (DBCA)
 *   [0]     Terminal Flag (TF)
 */

typedef struct {
    unsigned rt_addr;
    bool     message_error;
    bool     instrumentation;
    bool     service_request;
    bool     broadcast_cmd_received;
    bool     busy;
    bool     subsystem_flag;
    bool     dyn_bus_ctrl_accept;
    bool     terminal_flag;
} mil1553_status_t;

uint16_t          mil1553_status_encode(const mil1553_status_t* st);
mil1553_status_t  mil1553_status_decode(uint16_t payload);
mil1553_word_t    mil1553_status_to_word(const mil1553_status_t* st);

/* Returns true if any of the fault-signalling flags is set. */
bool mil1553_status_has_fault(const mil1553_status_t* st);

#endif
