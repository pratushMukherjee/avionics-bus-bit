#ifndef ABUS_1553_MONITOR_H
#define ABUS_1553_MONITOR_H

#include "abus/1553/word.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define MIL1553_MON_CAPACITY 4096u

typedef struct {
    mil1553_word_t log[MIL1553_MON_CAPACITY];
    size_t         count;
    unsigned       parity_errors_seen;
    unsigned       timing_violations_seen;
    bool           overflow;
} mil1553_monitor_t;

void   mil1553_monitor_init(mil1553_monitor_t* mon);
void   mil1553_monitor_observe(mil1553_monitor_t* mon, const mil1553_word_t* w);
size_t mil1553_monitor_count(const mil1553_monitor_t* mon);

#endif
