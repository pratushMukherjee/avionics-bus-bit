#include "unity.h"
#include "abus/util/parity.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_parity_all_zero(void) {
    /* 0 ones -> parity must be 1 to make total odd */
    TEST_ASSERT_EQUAL_UINT(1u, abus_parity_odd16(0x0000u));
}

static void test_parity_single_one(void) {
    /* 1 one -> parity must be 0 */
    TEST_ASSERT_EQUAL_UINT(0u, abus_parity_odd16(0x0001u));
    TEST_ASSERT_EQUAL_UINT(0u, abus_parity_odd16(0x8000u));
}

static void test_parity_all_ones(void) {
    /* 16 ones (even) -> parity 1 */
    TEST_ASSERT_EQUAL_UINT(1u, abus_parity_odd16(0xFFFFu));
}

static void test_parity_mixed_vectors(void) {
    /* 8 ones is even -> parity bit must be 1 to make total odd. */
    TEST_ASSERT_EQUAL_UINT(1u, abus_parity_odd16(0xAAAAu));  /* 8 ones */
    TEST_ASSERT_EQUAL_UINT(1u, abus_parity_odd16(0x5555u));  /* 8 ones */
    TEST_ASSERT_EQUAL_UINT(1u, abus_parity_odd16(0xF0F0u));  /* 8 ones */
}

static void test_parity_check_round_trip(void) {
    for (uint32_t v = 0; v < 0x10000u; v += 137u) {
        uint16_t p = (uint16_t)v;
        unsigned par = abus_parity_odd16(p);
        TEST_ASSERT_TRUE(abus_parity_check_odd16(p, par));
        TEST_ASSERT_FALSE(abus_parity_check_odd16(p, par ? 0u : 1u));
    }
}

static void test_parity_known_vectors(void) {
    /* 0x1234: 0001 0010 0011 0100 — ones = 5 (odd) -> parity = 0 */
    TEST_ASSERT_EQUAL_UINT(0u, abus_parity_odd16(0x1234u));
    /* 0xBEEF: 1011 1110 1110 1111 — ones = 13 (odd) -> parity = 0 */
    TEST_ASSERT_EQUAL_UINT(0u, abus_parity_odd16(0xBEEFu));
    /* 0x0001 -> ones = 1 -> parity = 0 */
    TEST_ASSERT_EQUAL_UINT(0u, abus_parity_odd16(0x0001u));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_parity_all_zero);
    RUN_TEST(test_parity_single_one);
    RUN_TEST(test_parity_all_ones);
    RUN_TEST(test_parity_mixed_vectors);
    RUN_TEST(test_parity_check_round_trip);
    RUN_TEST(test_parity_known_vectors);
    return UNITY_END();
}
