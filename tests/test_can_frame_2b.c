#include "unity.h"
#include "abus/can/frame.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_extended_id_round_trip(void) {
    /* 29-bit ID */
    can_frame_t f = { .id = 0x1ABCDEF0u & 0x1FFFFFFFu, .extended = true, .rtr = false, .dlc = 4u };
    f.data[0] = 0x11; f.data[1] = 0x22; f.data[2] = 0x33; f.data[3] = 0x44;
    can_frame_encode(&f);
    TEST_ASSERT_TRUE(f.crc_valid);

    can_frame_t rx = f;
    can_frame_validate(&rx);
    TEST_ASSERT_TRUE(rx.crc_valid);
}

static void test_extended_vs_standard_different_crc(void) {
    can_frame_t a = { .id = 0x123u, .extended = false, .rtr = false, .dlc = 0u };
    can_frame_t b = { .id = 0x123u, .extended = true,  .rtr = false, .dlc = 0u };
    can_frame_encode(&a);
    can_frame_encode(&b);
    TEST_ASSERT_NOT_EQUAL_UINT16(a.crc, b.crc);
}

static void test_extended_crc_detects_id_flip(void) {
    can_frame_t f = { .id = 0x1FFFFFFFu, .extended = true, .rtr = false, .dlc = 0u };
    can_frame_encode(&f);

    can_frame_t rx = f;
    rx.id ^= 0x1u;
    can_frame_validate(&rx);
    TEST_ASSERT_FALSE(rx.crc_valid);
}

static void test_extended_max_id_encodes(void) {
    can_frame_t f = { .id = 0x1FFFFFFFu, .extended = true, .rtr = false, .dlc = 8u };
    for (unsigned i = 0; i < 8u; ++i) {
        f.data[i] = (uint8_t)(i + 1u);
    }
    can_frame_encode(&f);
    can_frame_t rx = f;
    can_frame_validate(&rx);
    TEST_ASSERT_TRUE(rx.crc_valid);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_extended_id_round_trip);
    RUN_TEST(test_extended_vs_standard_different_crc);
    RUN_TEST(test_extended_crc_detects_id_flip);
    RUN_TEST(test_extended_max_id_encodes);
    return UNITY_END();
}
