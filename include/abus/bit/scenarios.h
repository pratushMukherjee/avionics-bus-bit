#ifndef ABUS_BIT_SCENARIOS_H
#define ABUS_BIT_SCENARIOS_H

#include "abus/bit/report.h"
#include "abus/bit/injector.h"
#include <stdbool.h>
#include <stddef.h>

/* Scenario file grammar (one directive per line, '#' starts a comment):
 *   SEED <uint>
 *   SEND_1553 rt=<N> tr=<0|1> sa=<N> wc=<N> [data=0xHEX,0xHEX,...]
 *   SEND_CAN id=<hex> [ext=1] [rtr=1] [data=0xHHHH...]
 *   INJECT <KIND> [pos=<N>] [mask=<hex>] <TARGET>
 *       KIND   := BIT_FLIP | PARITY_FLIP | CRC_CORRUPT | TIMING_VIOLATION
 *       TARGET := next          (applied to the next SEND_* directive)
 *   EXPECT_FAULT <flag>
 *       flag   := parity_error | crc_error | timing | bus_timeout | status_fault
 *   RESET
 *
 * Returns true if detected_mask == expected_mask. out_report optional.
 */
bool bit_scenario_run_file(const char* path, bit_report_t* out_report);

bool bit_scenario_run_buffer(const char* text, size_t len, bit_report_t* out_report);

#endif
