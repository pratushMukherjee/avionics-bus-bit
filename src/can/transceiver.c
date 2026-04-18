#include "abus/can/transceiver.h"
#include <string.h>

void can_transceiver_init(can_transceiver_t* tr) {
    memset(tr, 0, sizeof(*tr));
    tr->state = CAN_STATE_IDLE;
}

static size_t next_idx(size_t i, size_t cap) {
    return (i + 1u) % cap;
}

bool can_transceiver_tx_enqueue(can_transceiver_t* tr, const can_frame_t* f) {
    size_t nh = next_idx(tr->tx_head, CAN_TX_QUEUE);
    if (nh == tr->tx_tail) {
        return false; /* full */
    }
    tr->tx_q[tr->tx_head] = *f;
    tr->tx_head = nh;
    return true;
}

static bool rx_enqueue(can_transceiver_t* tr, const can_frame_t* f) {
    size_t nh = next_idx(tr->rx_head, CAN_RX_QUEUE);
    if (nh == tr->rx_tail) {
        return false;
    }
    tr->rx_q[tr->rx_head] = *f;
    tr->rx_head = nh;
    return true;
}

bool can_transceiver_rx_dequeue(can_transceiver_t* tr, can_frame_t* out) {
    if (tr->rx_tail == tr->rx_head) {
        return false;
    }
    *out = tr->rx_q[tr->rx_tail];
    tr->rx_tail = next_idx(tr->rx_tail, CAN_RX_QUEUE);
    return true;
}

bool can_transceiver_step(can_transceiver_t* tr, can_transceiver_t* rx_peer) {
    if (tr->tx_tail == tr->tx_head) {
        return false;
    }
    can_frame_t f = tr->tx_q[tr->tx_tail];
    tr->tx_tail   = next_idx(tr->tx_tail, CAN_TX_QUEUE);

    /* Peer validates CRC on reception. */
    can_frame_t received = f;
    can_frame_validate(&received);
    if (!received.crc_valid) {
        tr->crc_errors++;
        rx_peer->crc_errors++;
    }
    if (received.timing_late) {
        tr->timing_violations++;
        rx_peer->timing_violations++;
    }
    rx_enqueue(rx_peer, &received);
    tr->frames_sent++;
    rx_peer->frames_received++;
    return true;
}

size_t can_transceiver_tx_pending(const can_transceiver_t* tr) {
    if (tr->tx_head >= tr->tx_tail) {
        return tr->tx_head - tr->tx_tail;
    }
    return CAN_TX_QUEUE - (tr->tx_tail - tr->tx_head);
}

size_t can_transceiver_rx_pending(const can_transceiver_t* tr) {
    if (tr->rx_head >= tr->rx_tail) {
        return tr->rx_head - tr->rx_tail;
    }
    return CAN_RX_QUEUE - (tr->rx_tail - tr->rx_head);
}
