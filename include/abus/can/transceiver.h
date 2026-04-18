#ifndef ABUS_CAN_TRANSCEIVER_H
#define ABUS_CAN_TRANSCEIVER_H

#include "abus/can/frame.h"
#include <stdbool.h>
#include <stddef.h>

#define CAN_TX_QUEUE 16u
#define CAN_RX_QUEUE 16u

typedef enum {
    CAN_STATE_IDLE    = 0,
    CAN_STATE_SENDING = 1,
    CAN_STATE_ERROR   = 2
} can_state_t;

typedef struct {
    can_frame_t tx_q[CAN_TX_QUEUE];
    size_t      tx_head;
    size_t      tx_tail;

    can_frame_t rx_q[CAN_RX_QUEUE];
    size_t      rx_head;
    size_t      rx_tail;

    can_state_t state;
    unsigned    frames_sent;
    unsigned    frames_received;
    unsigned    crc_errors;
    unsigned    timing_violations;
} can_transceiver_t;

void can_transceiver_init(can_transceiver_t* tr);

bool can_transceiver_tx_enqueue(can_transceiver_t* tr, const can_frame_t* f);

/* Simulate the bus: pop the next TX frame, deliver to rx_peer. Returns false
 * if no frame to send. */
bool can_transceiver_step(can_transceiver_t* tr, can_transceiver_t* rx_peer);

bool can_transceiver_rx_dequeue(can_transceiver_t* tr, can_frame_t* out);

size_t can_transceiver_tx_pending(const can_transceiver_t* tr);
size_t can_transceiver_rx_pending(const can_transceiver_t* tr);

#endif
