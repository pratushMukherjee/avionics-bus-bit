#include "unity.h"
#include "abus/1553/bus.h"
#include "abus/1553/data.h"
#include "abus/1553/rt.h"
#include "abus/1553/monitor.h"
#include "abus/can/frame.h"
#include "abus/can/transceiver.h"

void setUp(void)    {}
void tearDown(void) {}

/* 1000-word scripted traffic over 1 BC + 2 RTs + 1 BM — assert no unexpected
 * faults and that monitor observes every word. */
static void test_1553_1000_word_stream(void) {
    mil1553_bus_t      bus;
    mil1553_rt_t       rt3, rt7;
    mil1553_monitor_t  mon;
    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt3, 3u);
    mil1553_rt_init(&rt7, 7u);
    mil1553_monitor_init(&mon);
    mil1553_bus_attach_rt(&bus, &rt3);
    mil1553_bus_attach_rt(&bus, &rt7);
    mil1553_bus_attach_monitor(&bus, &mon);

    /* 500 x (cmd + 1 data + status = 3 words) = 1500 monitor words,
     * well within MIL1553_MON_CAPACITY (4096).
     * Use 333 transactions to hit >= 1000 words monitored. */
    unsigned n_tx = 334u;
    for (unsigned i = 0; i < n_tx; ++i) {
        unsigned rt_addr = (i & 1u) ? 3u : 7u;
        mil1553_command_t cmd = { .rt_addr = rt_addr, .tr = 0u, .subaddr = 5u, .word_count = 1u };
        mil1553_word_t w = mil1553_data_make((uint16_t)(0x1000u + i));
        mil1553_status_t st;
        mil1553_tx_result_t r = mil1553_bus_bc_to_rt(&bus, &cmd, &w, 1u, &st);
        TEST_ASSERT_EQUAL_INT(MIL1553_TX_OK, r);
        TEST_ASSERT_FALSE(st.message_error);
    }
    TEST_ASSERT_EQUAL_UINT(0u, bus.faults);
    TEST_ASSERT_EQUAL_UINT(0u, bus.timeouts);
    TEST_ASSERT_TRUE(mil1553_monitor_count(&mon) >= 1000u);
    TEST_ASSERT_EQUAL_UINT(0u, mon.parity_errors_seen);
}

static void test_can_round_trip_stream(void) {
    can_transceiver_t a, b;
    can_transceiver_init(&a);
    can_transceiver_init(&b);

    /* Interleave send and drain so RX queue never overflows. */
    for (unsigned i = 0; i < 50u; ++i) {
        can_frame_t f = { .id = 0x100u + (i & 0x7u), .extended = false, .rtr = false, .dlc = 4u };
        f.data[0] = (uint8_t)i;
        f.data[1] = 0x22;
        f.data[2] = 0x33;
        f.data[3] = 0x44;
        can_frame_encode(&f);
        TEST_ASSERT_TRUE(can_transceiver_tx_enqueue(&a, &f));
        TEST_ASSERT_TRUE(can_transceiver_step(&a, &b));

        can_frame_t rx;
        TEST_ASSERT_TRUE(can_transceiver_rx_dequeue(&b, &rx));
        TEST_ASSERT_TRUE(rx.crc_valid);
        TEST_ASSERT_EQUAL_UINT8((uint8_t)i, rx.data[0]);
    }
    TEST_ASSERT_EQUAL_UINT(50u, a.frames_sent);
    TEST_ASSERT_EQUAL_UINT(50u, b.frames_received);
    TEST_ASSERT_EQUAL_UINT(0u, a.crc_errors);
    TEST_ASSERT_EQUAL_UINT(0u, b.crc_errors);
}

static void test_monitor_overflow_guard(void) {
    mil1553_monitor_t mon;
    mil1553_monitor_init(&mon);
    mil1553_word_t w = mil1553_data_make(0x1234u);
    for (unsigned i = 0; i < MIL1553_MON_CAPACITY + 10u; ++i) {
        mil1553_monitor_observe(&mon, &w);
    }
    TEST_ASSERT_TRUE(mon.overflow);
    TEST_ASSERT_EQUAL_UINT((unsigned)MIL1553_MON_CAPACITY, (unsigned)mon.count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_1553_1000_word_stream);
    RUN_TEST(test_can_round_trip_stream);
    RUN_TEST(test_monitor_overflow_guard);
    return UNITY_END();
}
