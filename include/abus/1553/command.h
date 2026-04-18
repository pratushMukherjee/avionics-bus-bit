#ifndef ABUS_1553_COMMAND_H
#define ABUS_1553_COMMAND_H

#include "abus/1553/word.h"
#include <stdint.h>
#include <stdbool.h>

/* MIL-STD-1553 command word layout (bits 15..0):
 *   [15:11] RT address (5 bits, 0..31; 31 = broadcast)
 *   [10]    T/R bit    (1 = transmit from RT, 0 = receive to RT)
 *   [9:5]   subaddress (5 bits; 0 or 31 = mode code)
 *   [4:0]   word count or mode code (5 bits; 0 means 32 for word count)
 */

#define MIL1553_BROADCAST_ADDR 31u
#define MIL1553_MODE_SUBADDR_A 0u
#define MIL1553_MODE_SUBADDR_B 31u

typedef struct {
    unsigned rt_addr;    /* 0..31 */
    unsigned tr;         /* 0 = receive, 1 = transmit */
    unsigned subaddr;    /* 0..31 */
    unsigned word_count; /* 1..32 (0 encoded as 0 in the field meaning 32) */
} mil1553_command_t;

uint16_t       mil1553_command_encode(const mil1553_command_t* cmd);
mil1553_command_t mil1553_command_decode(uint16_t payload);
mil1553_word_t mil1553_command_to_word(const mil1553_command_t* cmd);

bool mil1553_command_is_mode(const mil1553_command_t* cmd);
bool mil1553_command_is_broadcast(const mil1553_command_t* cmd);

#endif
