#include "unity.h"
#include "abus/1553/status.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_empty_status(void) {
    mil1553_status_t st = { .rt_addr = 3u };
    uint16_t e = mil1553_status_encode(&st);
    /* rt=3 in [15:11], all other bits 0 -> 0001 1000 0000 0000 = 0x1800 */
    TEST_ASSERT_EQUAL_HEX16(0x1800u, e);
    mil1553_status_t d = mil1553_status_decode(e);
    TEST_ASSERT_EQUAL_UINT(3u, d.rt_addr);
    TEST_ASSERT_FALSE(d.message_error);
    TEST_ASSERT_FALSE(d.terminal_flag);
}

static void test_all_flags_set(void) {
    mil1553_status_t st = {
        .rt_addr                = 5u,
        .message_error          = true,
        .instrumentation        = true,
        .service_request        = true,
        .broadcast_cmd_received = true,
        .busy                   = true,
        .subsystem_flag         = true,
        .dyn_bus_ctrl_accept    = true,
        .terminal_flag          = true,
    };
    uint16_t e = mil1553_status_encode(&st);
    mil1553_status_t d = mil1553_status_decode(e);
    TEST_ASSERT_EQUAL_UINT(5u, d.rt_addr);
    TEST_ASSERT_TRUE(d.message_error);
    TEST_ASSERT_TRUE(d.instrumentation);
    TEST_ASSERT_TRUE(d.service_request);
    TEST_ASSERT_TRUE(d.broadcast_cmd_received);
    TEST_ASSERT_TRUE(d.busy);
    TEST_ASSERT_TRUE(d.subsystem_flag);
    TEST_ASSERT_TRUE(d.dyn_bus_ctrl_accept);
    TEST_ASSERT_TRUE(d.terminal_flag);
}

static void test_message_error_bit(void) {
    mil1553_status_t st = { .rt_addr = 1u, .message_error = true };
    uint16_t e = mil1553_status_encode(&st);
    /* [15:11]=00001  [10]=1 -> 0000 1100 0000 0000 = 0x0C00 */
    TEST_ASSERT_EQUAL_HEX16(0x0C00u, e);
}

static void test_terminal_flag_bit(void) {
    mil1553_status_t st = { .rt_addr = 1u, .terminal_flag = true };
    uint16_t e = mil1553_status_encode(&st);
    /* [15:11]=00001 [0]=1 -> 0000 1000 0000 0001 = 0x0801 */
    TEST_ASSERT_EQUAL_HEX16(0x0801u, e);
}

static void test_has_fault_semantics(void) {
    mil1553_status_t st = { .rt_addr = 1u };
    TEST_ASSERT_FALSE(mil1553_status_has_fault(&st));
    st.busy = true;
    TEST_ASSERT_TRUE(mil1553_status_has_fault(&st));
    st.busy = false;
    st.message_error = true;
    TEST_ASSERT_TRUE(mil1553_status_has_fault(&st));
}

static void test_reserved_bits_are_zero(void) {
    mil1553_status_t st = {
        .rt_addr                = 31u,
        .message_error          = true,
        .service_request        = true,
        .broadcast_cmd_received = true,
        .busy                   = true,
        .subsystem_flag         = true,
        .dyn_bus_ctrl_accept    = true,
        .terminal_flag          = true,
    };
    uint16_t e = mil1553_status_encode(&st);
    /* Bits [7:5] must be 0 */
    TEST_ASSERT_EQUAL_UINT(0u, (e >> 5) & 0x7u);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_empty_status);
    RUN_TEST(test_all_flags_set);
    RUN_TEST(test_message_error_bit);
    RUN_TEST(test_terminal_flag_bit);
    RUN_TEST(test_has_fault_semantics);
    RUN_TEST(test_reserved_bits_are_zero);
    return UNITY_END();
}
