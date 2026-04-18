#include "abus/1553/monitor.h"
#include <string.h>

void mil1553_monitor_init(mil1553_monitor_t* mon) {
    memset(mon, 0, sizeof(*mon));
}

void mil1553_monitor_observe(mil1553_monitor_t* mon, const mil1553_word_t* w) {
    if (mon->count < MIL1553_MON_CAPACITY) {
        mon->log[mon->count++] = *w;
    } else {
        mon->overflow = true;
    }
    if (!mil1553_word_parity_ok(w)) {
        mon->parity_errors_seen++;
    }
    if (w->timing_late) {
        mon->timing_violations_seen++;
    }
}

size_t mil1553_monitor_count(const mil1553_monitor_t* mon) {
    return mon->count;
}
