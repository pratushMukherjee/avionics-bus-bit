#include "unity.h"
#include "abus/bit/injector.h"
#include "abus/1553/data.h"
#include "abus/1553/word.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_bit_flip_1553_breaks_parity(void) {
    mil1553_word_t w = mil1553_data_make(0x1234u);
    TEST_ASSERT_TRUE(mil1553_word_parity_ok(&w));
    bit_fault_spec_t s = { .kind = BIT_FAULT_BIT_FLIP, .position = 3u };
    TEST_ASSERT_TRUE(bit_inject_1553(&w, &s));
    TEST_ASSERT_FALSE(mil1553_word_parity_ok(&w));
}

static void test_parity_flip_1553(void) {
    mil1553_word_t w = mil1553_data_make(0xAAAAu);
    TEST_ASSERT_TRUE(mil1553_word_parity_ok(&w));
    bit_fault_spec_t s = { .kind = BIT_FAULT_PARITY_FLIP };
    TEST_ASSERT_TRUE(bit_inject_1553(&w, &s));
    TEST_ASSERT_FALSE(mil1553_word_parity_ok(&w));
}

static void test_timing_flag_1553(void) {
    mil1553_word_t w = mil1553_data_make(0x0001u);
    TEST_ASSERT_FALSE(w.timing_late);
    bit_fault_spec_t s = { .kind = BIT_FAULT_TIMING_VIOLATION };
    TEST_ASSERT_TRUE(bit_inject_1553(&w, &s));
    TEST_ASSERT_TRUE(w.timing_late);
}

static void test_crc_corrupt_can(void) {
    can_frame_t f = { .id = 0x123u, .extended = false, .rtr = false, .dlc = 2u };
    f.data[0] = 0x11; f.data[1] = 0x22;
    /* encode */
    extern void can_frame_encode(can_frame_t* f);
    extern void can_frame_validate(can_frame_t* f);
    can_frame_encode(&f);
    uint16_t orig = f.crc;

    bit_fault_spec_t s = { .kind = BIT_FAULT_CRC_CORRUPT, .mask = 0x55u };
    TEST_ASSERT_TRUE(bit_inject_can(&f, &s));
    TEST_ASSERT_NOT_EQUAL_UINT16(orig, f.crc);
    can_frame_validate(&f);
    TEST_ASSERT_FALSE(f.crc_valid);
}

static void test_rng_deterministic(void) {
    bit_rng_t a, b;
    bit_rng_init(&a, 42u);
    bit_rng_init(&b, 42u);
    for (unsigned i = 0; i < 32u; ++i) {
        TEST_ASSERT_EQUAL_UINT32(bit_rng_next(&a), bit_rng_next(&b));
    }
}

static void test_rng_range_bounds(void) {
    bit_rng_t r;
    bit_rng_init(&r, 7u);
    for (unsigned i = 0; i < 256u; ++i) {
        unsigned v = bit_rng_range(&r, 3u, 9u);
        TEST_ASSERT_TRUE(v >= 3u && v <= 9u);
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bit_flip_1553_breaks_parity);
    RUN_TEST(test_parity_flip_1553);
    RUN_TEST(test_timing_flag_1553);
    RUN_TEST(test_crc_corrupt_can);
    RUN_TEST(test_rng_deterministic);
    RUN_TEST(test_rng_range_bounds);
    return UNITY_END();
}
