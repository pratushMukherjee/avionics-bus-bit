#ifndef ABUS_1553_DATA_H
#define ABUS_1553_DATA_H

#include "abus/1553/word.h"
#include <stdint.h>

/* Data word: 16-bit payload, odd parity, DATA sync. */

mil1553_word_t mil1553_data_make(uint16_t payload);
uint16_t       mil1553_data_payload(const mil1553_word_t* w);

#endif
