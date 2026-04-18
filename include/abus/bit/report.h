#ifndef ABUS_BIT_REPORT_H
#define ABUS_BIT_REPORT_H

#include <stdbool.h>
#include <stdint.h>

/* Fault-bitmask used in BIT reports. These correspond 1:1 with
 * EXPECT_FAULT directive strings. */
typedef enum {
    BIT_DETECT_NONE           = 0,
    BIT_DETECT_PARITY_ERROR   = 1u << 0,
    BIT_DETECT_CRC_ERROR      = 1u << 1,
    BIT_DETECT_TIMING         = 1u << 2,
    BIT_DETECT_BUS_TIMEOUT    = 1u << 3,
    BIT_DETECT_STATUS_FAULT   = 1u << 4
} bit_detect_flag_t;

typedef struct {
    uint32_t detected_mask; /* union of bit_detect_flag_t values observed */
    uint32_t expected_mask; /* union of bit_detect_flag_t values asserted by scenario */
    unsigned steps_executed;
    unsigned faults_injected;
    bool     mismatch;      /* detected_mask != expected_mask */
} bit_report_t;

const char* bit_detect_flag_name(bit_detect_flag_t f);

#endif
