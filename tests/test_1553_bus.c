#include "unity.h"
#include "abus/1553/bus.h"
#include "abus/1553/data.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_bc_to_rt_nominal(void) {
    mil1553_bus_t bus;
    mil1553_rt_t  rt;
    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt, 3u);
    TEST_ASSERT_TRUE(mil1553_bus_attach_rt(&bus, &rt));

    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 2u };
    mil1553_word_t    payload[2] = {
        mil1553_data_make(0x1111u),
        mil1553_data_make(0x2222u),
    };
    mil1553_status_t st;
    mil1553_tx_result_t r = mil1553_bus_bc_to_rt(&bus, &cmd, payload, 2u, &st);
    TEST_ASSERT_EQUAL_INT(MIL1553_TX_OK, r);
    TEST_ASSERT_EQUAL_UINT(3u, st.rt_addr);
    TEST_ASSERT_FALSE(st.message_error);
    TEST_ASSERT_EQUAL_UINT(1u, rt.messages_received);
}

static void test_bc_to_rt_no_responder(void) {
    mil1553_bus_t bus;
    mil1553_bus_init(&bus);
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 1u };
    mil1553_word_t w = mil1553_data_make(0x1234u);
    mil1553_status_t st;
    mil1553_tx_result_t r = mil1553_bus_bc_to_rt(&bus, &cmd, &w, 1u, &st);
    TEST_ASSERT_EQUAL_INT(MIL1553_TX_NO_RESPONDER, r);
    TEST_ASSERT_EQUAL_UINT(1u, bus.timeouts);
}

static void test_rt_to_bc_round_trip(void) {
    mil1553_bus_t bus;
    mil1553_rt_t  rt;
    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt, 7u);
    mil1553_bus_attach_rt(&bus, &rt);

    /* First, store data in RT subaddress 5 via a receive transaction. */
    {
        mil1553_command_t cmd = { .rt_addr = 7u, .tr = 0u, .subaddr = 5u, .word_count = 3u };
        mil1553_word_t p[3] = {
            mil1553_data_make(0xAAAAu),
            mil1553_data_make(0xBBBBu),
            mil1553_data_make(0xCCCCu),
        };
        mil1553_status_t st;
        TEST_ASSERT_EQUAL_INT(MIL1553_TX_OK,
                              mil1553_bus_bc_to_rt(&bus, &cmd, p, 3u, &st));
    }

    mil1553_command_t cmd = { .rt_addr = 7u, .tr = 1u, .subaddr = 5u, .word_count = 3u };
    mil1553_word_t buf[3];
    size_t n = 0;
    mil1553_status_t st;
    mil1553_tx_result_t r = mil1553_bus_rt_to_bc(&bus, &cmd, buf, 3u, &n, &st);
    TEST_ASSERT_EQUAL_INT(MIL1553_TX_OK, r);
    TEST_ASSERT_EQUAL_UINT(3u, (unsigned)n);
    TEST_ASSERT_EQUAL_HEX16(0xAAAAu, buf[0].payload);
    TEST_ASSERT_EQUAL_HEX16(0xBBBBu, buf[1].payload);
    TEST_ASSERT_EQUAL_HEX16(0xCCCCu, buf[2].payload);
}

static void test_bus_monitor_observes_traffic(void) {
    mil1553_bus_t      bus;
    mil1553_rt_t       rt;
    mil1553_monitor_t  mon;
    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt, 3u);
    mil1553_monitor_init(&mon);
    mil1553_bus_attach_rt(&bus, &rt);
    mil1553_bus_attach_monitor(&bus, &mon);

    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 1u };
    mil1553_word_t w = mil1553_data_make(0x1234u);
    mil1553_status_t st;
    (void)mil1553_bus_bc_to_rt(&bus, &cmd, &w, 1u, &st);
    /* Observed: command + data + status = 3 words. */
    TEST_ASSERT_EQUAL_UINT(3u, (unsigned)mil1553_monitor_count(&mon));
}

static void test_broadcast_receive(void) {
    mil1553_bus_t bus;
    mil1553_rt_t  rt3, rt7;
    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt3, 3u);
    mil1553_rt_init(&rt7, 7u);
    mil1553_bus_attach_rt(&bus, &rt3);
    mil1553_bus_attach_rt(&bus, &rt7);

    mil1553_command_t cmd = { .rt_addr = 31u, .tr = 0u, .subaddr = 6u, .word_count = 1u };
    mil1553_word_t w = mil1553_data_make(0xABCDu);
    mil1553_status_t st;
    mil1553_tx_result_t r = mil1553_bus_bc_to_rt(&bus, &cmd, &w, 1u, &st);
    TEST_ASSERT_EQUAL_INT(MIL1553_TX_OK, r);
    TEST_ASSERT_EQUAL_UINT(1u, rt3.messages_received);
    TEST_ASSERT_EQUAL_UINT(1u, rt7.messages_received);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bc_to_rt_nominal);
    RUN_TEST(test_bc_to_rt_no_responder);
    RUN_TEST(test_rt_to_bc_round_trip);
    RUN_TEST(test_bus_monitor_observes_traffic);
    RUN_TEST(test_broadcast_receive);
    return UNITY_END();
}
