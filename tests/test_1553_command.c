#include "unity.h"
#include "abus/1553/command.h"
#include "abus/1553/word.h"

void setUp(void)    {}
void tearDown(void) {}

static void test_encode_fields(void) {
    /* rt=3 tr=1 sa=2 wc=5:
     * [15:11]=00011  [10]=1  [9:5]=00010  [4:0]=00101
     * = 0001 1100 0100 0101 = 0x1C45 */
    mil1553_command_t c = { .rt_addr = 3u, .tr = 1u, .subaddr = 2u, .word_count = 5u };
    TEST_ASSERT_EQUAL_HEX16(0x1C45u, mil1553_command_encode(&c));
}

static void test_encode_broadcast(void) {
    mil1553_command_t c = { .rt_addr = 31u, .tr = 0u, .subaddr = 1u, .word_count = 3u };
    uint16_t e = mil1553_command_encode(&c);
    /* RT=31 bits [15:11]=11111, tr=0 bit10=0, sa=1 [9:5]=00001, wc=3 [4:0]=00011
     * = 1111 1000 0010 0011 = 0xF823 */
    TEST_ASSERT_EQUAL_HEX16(0xF823u, e);
    mil1553_command_t d = mil1553_command_decode(e);
    TEST_ASSERT_EQUAL_UINT(31u, d.rt_addr);
    TEST_ASSERT_TRUE(mil1553_command_is_broadcast(&d));
}

static void test_wc_32_round_trip(void) {
    /* wc=32 encodes as field 0, but the subaddress is NOT a mode code. */
    mil1553_command_t c = { .rt_addr = 10u, .tr = 0u, .subaddr = 5u, .word_count = 32u };
    uint16_t e = mil1553_command_encode(&c);
    mil1553_command_t d = mil1553_command_decode(e);
    TEST_ASSERT_EQUAL_UINT(32u, d.word_count);
}

static void test_mode_subaddress(void) {
    /* subaddr=0 is mode code; word_count field is interpreted as mode code. */
    mil1553_command_t c = { .rt_addr = 5u, .tr = 1u, .subaddr = 0u, .word_count = 2u };
    uint16_t e = mil1553_command_encode(&c);
    mil1553_command_t d = mil1553_command_decode(e);
    TEST_ASSERT_TRUE(mil1553_command_is_mode(&d));
    TEST_ASSERT_EQUAL_UINT(2u, d.word_count);
}

static void test_decode_roundtrip_table(void) {
    mil1553_command_t cases[] = {
        { .rt_addr = 0u,  .tr = 0u, .subaddr = 0u,  .word_count = 1u  },
        { .rt_addr = 1u,  .tr = 1u, .subaddr = 1u,  .word_count = 1u  },
        { .rt_addr = 15u, .tr = 0u, .subaddr = 15u, .word_count = 15u },
        { .rt_addr = 30u, .tr = 1u, .subaddr = 30u, .word_count = 31u },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint16_t e = mil1553_command_encode(&cases[i]);
        mil1553_command_t d = mil1553_command_decode(e);
        TEST_ASSERT_EQUAL_UINT(cases[i].rt_addr,    d.rt_addr);
        TEST_ASSERT_EQUAL_UINT(cases[i].tr,         d.tr);
        TEST_ASSERT_EQUAL_UINT(cases[i].subaddr,    d.subaddr);
        TEST_ASSERT_EQUAL_UINT(cases[i].word_count, d.word_count);
    }
}

static void test_command_to_word_parity(void) {
    mil1553_command_t c = { .rt_addr = 3u, .tr = 1u, .subaddr = 2u, .word_count = 5u };
    mil1553_word_t w = mil1553_command_to_word(&c);
    TEST_ASSERT_EQUAL_UINT(MIL1553_SYNC_COMMAND, w.sync);
    TEST_ASSERT_TRUE(mil1553_word_parity_ok(&w));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_encode_fields);
    RUN_TEST(test_encode_broadcast);
    RUN_TEST(test_wc_32_round_trip);
    RUN_TEST(test_mode_subaddress);
    RUN_TEST(test_decode_roundtrip_table);
    RUN_TEST(test_command_to_word_parity);
    return UNITY_END();
}
