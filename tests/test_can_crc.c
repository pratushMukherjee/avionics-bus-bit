#include "unity.h"
#include "abus/can/crc.h"
#include "abus/util/crc.h"

void setUp(void)    {}
void tearDown(void) {}

/* The CRC-15 of a single input '1' bit is 0x4599 (polynomial value).
 * We validate this invariant bit-by-bit. */
static void test_crc15_single_bit_one(void) {
    uint16_t c = abus_crc15_init();
    c = abus_crc15_update_bit(c, 1u);
    /* After one '1' bit: crc = 0 shifted left with XOR poly since top bit
     * was 0 initially -> crc_hi(0) XOR 1 = 1 -> shift + XOR poly:
     * (0 << 1) & mask = 0, then XOR poly & mask = 0x4599 */
    TEST_ASSERT_EQUAL_HEX16(0x4599u, abus_crc15_final(c));
}

/* A sequence of eight zero bits keeps CRC at 0. */
static void test_crc15_eight_zeros(void) {
    uint16_t c = abus_crc15_init();
    c = abus_crc15_update_bits(c, 0u, 8u);
    TEST_ASSERT_EQUAL_HEX16(0x0000u, abus_crc15_final(c));
}

/* CRC is within 15 bits always. */
static void test_crc15_bounds(void) {
    uint16_t c = abus_crc15_init();
    c = abus_crc15_update_bits(c, 0xFFFFFFFFu, 32u);
    TEST_ASSERT_TRUE(abus_crc15_final(c) <= 0x7FFFu);
}

/* Two identical inputs produce identical CRC. */
static void test_crc15_deterministic(void) {
    uint8_t data[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    uint16_t a = abus_crc15_bytes(data, sizeof(data));
    uint16_t b = abus_crc15_bytes(data, sizeof(data));
    TEST_ASSERT_EQUAL_HEX16(a, b);
}

/* CAN 2.0A minimal frame (SOF|ID=0x000|RTR=0|IDE=0|r0=0|DLC=0, no data)
 * has a CRC derived from 17 bits of zero. CRC of 17 zeros = 0. */
static void test_can_minimal_frame_crc(void) {
    can_frame_t f = { .id = 0x000u, .extended = false, .rtr = false, .dlc = 0u };
    uint16_t crc = can_crc15_for_frame(&f);
    TEST_ASSERT_EQUAL_HEX16(0x0000u, crc);
}

/* Known vector: CAN 2.0A, ID=0x000, DLC=0, no data, but RTR=1 — bits are
 * 0 | 11*0 | 1 | 0 | 0 | 0000 = 1 in position 12 from LSB view. Compute
 * expected via direct CRC-15 of these bits. */
static void test_can_frame_rtr_crc_matches_bitwise(void) {
    can_frame_t f = { .id = 0x000u, .extended = false, .rtr = true, .dlc = 0u };
    uint16_t got = can_crc15_for_frame(&f);

    uint16_t c = abus_crc15_init();
    /* SOF 0, 11 ID zeros, RTR 1, IDE 0, r0 0, DLC 0000 */
    c = abus_crc15_update_bit(c, 0);       /* SOF */
    c = abus_crc15_update_bits(c, 0u, 11u);/* ID */
    c = abus_crc15_update_bit(c, 1);       /* RTR */
    c = abus_crc15_update_bit(c, 0);       /* IDE */
    c = abus_crc15_update_bit(c, 0);       /* r0 */
    c = abus_crc15_update_bits(c, 0u, 4u); /* DLC */
    uint16_t expected = abus_crc15_final(c);
    TEST_ASSERT_EQUAL_HEX16(expected, got);
}

/* Flipping any one input bit must change the CRC (CRC-15 has Hamming
 * distance >=6 up to ~127 bits; single-bit change definitely detectable). */
static void test_crc15_single_bit_detect(void) {
    can_frame_t a = { .id = 0x123u, .extended = false, .rtr = false, .dlc = 4u };
    a.data[0] = 0xDE; a.data[1] = 0xAD; a.data[2] = 0xBE; a.data[3] = 0xEF;
    uint16_t crc_a = can_crc15_for_frame(&a);

    for (unsigned byte = 0; byte < a.dlc; ++byte) {
        for (unsigned bit = 0; bit < 8u; ++bit) {
            can_frame_t b = a;
            b.data[byte] ^= (uint8_t)(1u << bit);
            uint16_t crc_b = can_crc15_for_frame(&b);
            TEST_ASSERT_NOT_EQUAL_UINT16(crc_a, crc_b);
        }
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_crc15_single_bit_one);
    RUN_TEST(test_crc15_eight_zeros);
    RUN_TEST(test_crc15_bounds);
    RUN_TEST(test_crc15_deterministic);
    RUN_TEST(test_can_minimal_frame_crc);
    RUN_TEST(test_can_frame_rtr_crc_matches_bitwise);
    RUN_TEST(test_crc15_single_bit_detect);
    return UNITY_END();
}
