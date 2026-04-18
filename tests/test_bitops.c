#include "unity.h"
#include "abus/util/bitops.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_bits_get_low(void) {
    TEST_ASSERT_EQUAL_UINT32(0x5u, abus_bits_get(0x12345u, 3, 0));
}

static void test_bits_get_mid(void) {
    /* Bits [15:8] of 0xAABBCCDD = 0xCC */
    TEST_ASSERT_EQUAL_UINT32(0xCCu, abus_bits_get(0xAABBCCDDu, 15, 8));
}

static void test_bits_set_field(void) {
    uint32_t v = 0;
    v = abus_bits_set(v, 7, 4, 0xAu);
    TEST_ASSERT_EQUAL_UINT32(0xA0u, v);
    v = abus_bits_set(v, 3, 0, 0x5u);
    TEST_ASSERT_EQUAL_UINT32(0xA5u, v);
}

static void test_bits_set_overwrites(void) {
    uint32_t v = 0xFFFFu;
    v = abus_bits_set(v, 7, 0, 0x12u);
    TEST_ASSERT_EQUAL_UINT32(0xFF12u, v);
}

static void test_popcount_zero(void) {
    TEST_ASSERT_EQUAL_UINT(0u, abus_popcount32(0u));
}

static void test_popcount_all(void) {
    TEST_ASSERT_EQUAL_UINT(32u, abus_popcount32(0xFFFFFFFFu));
}

static void test_popcount_mixed(void) {
    TEST_ASSERT_EQUAL_UINT(4u, abus_popcount32(0x17u));  /* 0001 0111 */
    TEST_ASSERT_EQUAL_UINT(3u, abus_popcount32(0x07u));
    TEST_ASSERT_EQUAL_UINT(8u, abus_popcount32(0xFFu));
}

static void test_bit_toggle_round_trip(void) {
    uint32_t v = 0x1234u;
    uint32_t t = abus_bit_toggle(abus_bit_toggle(v, 3u), 3u);
    TEST_ASSERT_EQUAL_UINT32(v, t);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bits_get_low);
    RUN_TEST(test_bits_get_mid);
    RUN_TEST(test_bits_set_field);
    RUN_TEST(test_bits_set_overwrites);
    RUN_TEST(test_popcount_zero);
    RUN_TEST(test_popcount_all);
    RUN_TEST(test_popcount_mixed);
    RUN_TEST(test_bit_toggle_round_trip);
    return UNITY_END();
}
