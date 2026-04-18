#include "unity.h"
#include "abus/can/frame.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_encode_round_trip(void) {
    can_frame_t f = { .id = 0x123u, .extended = false, .rtr = false, .dlc = 4u };
    f.data[0] = 0xDE; f.data[1] = 0xAD; f.data[2] = 0xBE; f.data[3] = 0xEF;
    can_frame_encode(&f);
    TEST_ASSERT_TRUE(f.crc_valid);

    can_frame_t rx = f;
    can_frame_validate(&rx);
    TEST_ASSERT_TRUE(rx.crc_valid);
}

static void test_encode_zero_data(void) {
    can_frame_t f = { .id = 0x000u, .extended = false, .rtr = false, .dlc = 0u };
    can_frame_encode(&f);
    TEST_ASSERT_TRUE(f.crc_valid);
    /* CRC is 15-bit */
    TEST_ASSERT_EQUAL_UINT16(f.crc & 0x7FFFu, f.crc);
}

static void test_crc_detects_single_bit_flip(void) {
    can_frame_t f = { .id = 0x7FFu, .extended = false, .rtr = false, .dlc = 2u };
    f.data[0] = 0xAA; f.data[1] = 0x55;
    can_frame_encode(&f);

    can_frame_t rx = f;
    rx.data[0] ^= 0x01;
    can_frame_validate(&rx);
    TEST_ASSERT_FALSE(rx.crc_valid);
}

static void test_rtr_frame_has_no_data_in_crc(void) {
    can_frame_t f = { .id = 0x321u, .extended = false, .rtr = true, .dlc = 4u };
    f.data[0] = 0xFF; f.data[1] = 0xFF; f.data[2] = 0xFF; f.data[3] = 0xFF;
    can_frame_encode(&f);
    uint16_t crc_with_data = f.crc;

    can_frame_t f2 = f;
    f2.data[0] = 0x00;
    can_frame_encode(&f2);
    TEST_ASSERT_EQUAL_UINT16(crc_with_data, f2.crc);
}

static void test_dlc_clamped(void) {
    can_frame_t f = { .id = 0x100u, .extended = false, .rtr = false, .dlc = 99u };
    can_frame_encode(&f);
    TEST_ASSERT_EQUAL_UINT(CAN_MAX_DLC, f.dlc);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_encode_round_trip);
    RUN_TEST(test_encode_zero_data);
    RUN_TEST(test_crc_detects_single_bit_flip);
    RUN_TEST(test_rtr_frame_has_no_data_in_crc);
    RUN_TEST(test_dlc_clamped);
    return UNITY_END();
}
