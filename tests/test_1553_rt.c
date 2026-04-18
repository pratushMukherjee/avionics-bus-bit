#include "unity.h"
#include "abus/1553/rt.h"
#include "abus/1553/data.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_rt_should_respond_addressed(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 1u, .word_count = 1u };
    TEST_ASSERT_TRUE(mil1553_rt_should_respond(&rt, &cmd));
}

static void test_rt_should_ignore_other_rt(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 5u, .tr = 0u, .subaddr = 1u, .word_count = 1u };
    TEST_ASSERT_FALSE(mil1553_rt_should_respond(&rt, &cmd));
}

static void test_rt_should_respond_broadcast(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 31u, .tr = 0u, .subaddr = 1u, .word_count = 1u };
    TEST_ASSERT_TRUE(mil1553_rt_should_respond(&rt, &cmd));
}

static void test_rt_offline_ignores(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    rt.online = false;
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 1u, .word_count = 1u };
    TEST_ASSERT_FALSE(mil1553_rt_should_respond(&rt, &cmd));
}

static void test_rt_receive_stores_data(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 2u };
    mil1553_word_t p[2] = {
        mil1553_data_make(0x1111u),
        mil1553_data_make(0x2222u),
    };
    mil1553_status_t st;
    TEST_ASSERT_TRUE(mil1553_rt_handle_receive(&rt, &cmd, p, 2u, &st));
    TEST_ASSERT_EQUAL_UINT(2u, (unsigned)rt.subaddrs[5].count);
    TEST_ASSERT_EQUAL_HEX16(0x1111u, rt.subaddrs[5].buffer[0]);
    TEST_ASSERT_EQUAL_HEX16(0x2222u, rt.subaddrs[5].buffer[1]);
}

static void test_rt_receive_rejects_bad_parity(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 1u };
    mil1553_word_t bad = mil1553_data_make(0x1234u);
    bad.parity = bad.parity ? 0u : 1u; /* flip */
    mil1553_status_t st;
    TEST_ASSERT_FALSE(mil1553_rt_handle_receive(&rt, &cmd, &bad, 1u, &st));
    TEST_ASSERT_TRUE(st.message_error);
}

static void test_rt_transmit_fills_buffer(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    /* stage data in subaddress 5 */
    rt.subaddrs[5].buffer[0] = 0xDEADu;
    rt.subaddrs[5].buffer[1] = 0xBEEFu;
    rt.subaddrs[5].count     = 2u;

    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 1u, .subaddr = 5u, .word_count = 2u };
    mil1553_word_t out[2];
    size_t n = 0;
    mil1553_status_t st;
    TEST_ASSERT_TRUE(mil1553_rt_handle_transmit(&rt, &cmd, out, 2u, &n, &st));
    TEST_ASSERT_EQUAL_UINT(2u, (unsigned)n);
    TEST_ASSERT_EQUAL_HEX16(0xDEADu, out[0].payload);
    TEST_ASSERT_EQUAL_HEX16(0xBEEFu, out[1].payload);
}

static void test_rt_mode_code_transmit(void) {
    mil1553_rt_t rt;
    mil1553_rt_init(&rt, 3u);
    mil1553_command_t cmd = { .rt_addr = 3u, .tr = 1u, .subaddr = 0u, .word_count = 2u };
    mil1553_word_t out[2];
    size_t n = 0;
    mil1553_status_t st;
    TEST_ASSERT_TRUE(mil1553_rt_handle_transmit(&rt, &cmd, out, 2u, &n, &st));
    TEST_ASSERT_EQUAL_UINT(1u, (unsigned)n); /* canned single-word response */
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_rt_should_respond_addressed);
    RUN_TEST(test_rt_should_ignore_other_rt);
    RUN_TEST(test_rt_should_respond_broadcast);
    RUN_TEST(test_rt_offline_ignores);
    RUN_TEST(test_rt_receive_stores_data);
    RUN_TEST(test_rt_receive_rejects_bad_parity);
    RUN_TEST(test_rt_transmit_fills_buffer);
    RUN_TEST(test_rt_mode_code_transmit);
    return UNITY_END();
}
