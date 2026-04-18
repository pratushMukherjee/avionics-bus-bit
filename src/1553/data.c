#include "abus/1553/data.h"
#include "abus/util/parity.h"

mil1553_word_t mil1553_data_make(uint16_t payload) {
    mil1553_word_t w;
    w.sync        = MIL1553_SYNC_DATA;
    w.payload     = payload;
    w.parity      = abus_parity_odd16(payload);
    w.timing_late = false;
    return w;
}

uint16_t mil1553_data_payload(const mil1553_word_t* w) {
    return w->payload;
}

/* word.h helper API also lives here to keep the word module lean. */
mil1553_word_t mil1553_word_make(mil1553_sync_t sync, uint16_t payload) {
    mil1553_word_t w;
    w.sync        = sync;
    w.payload     = payload;
    w.parity      = abus_parity_odd16(payload);
    w.timing_late = false;
    return w;
}

bool mil1553_word_parity_ok(const mil1553_word_t* w) {
    return abus_parity_check_odd16(w->payload, w->parity);
}
