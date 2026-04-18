#include "unity.h"
#include "abus/bit/scenarios.h"
#include "abus/bit/report.h"

#include <string.h>

void setUp(void)    {}
void tearDown(void) {}

static void assert_file_passes(const char* path) {
    bit_report_t r;
    bool ok = bit_scenario_run_file(path, &r);
    if (!ok) {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "scenario %s: detected=0x%X expected=0x%X injected=%u",
                 path, r.detected_mask, r.expected_mask, r.faults_injected);
        TEST_FAIL_MESSAGE(msg);
    }
}

static void test_scenario_nominal(void) {
    assert_file_passes("data/bit_scenarios/nominal.txt");
}

static void test_scenario_bit_flip(void) {
    assert_file_passes("data/bit_scenarios/bit_flip.txt");
}

static void test_scenario_parity_fault(void) {
    assert_file_passes("data/bit_scenarios/parity_fault.txt");
}

static void test_scenario_crc_fault(void) {
    assert_file_passes("data/bit_scenarios/crc_fault.txt");
}

static void test_scenario_timing(void) {
    assert_file_passes("data/bit_scenarios/timing_violation.txt");
}

static void test_scenario_buffer_simple(void) {
    static const char script[] =
        "SEND_1553 rt=3 tr=0 sa=5 wc=1 data=0x1234\n";
    bit_report_t r;
    TEST_ASSERT_TRUE(bit_scenario_run_buffer(script, sizeof(script) - 1u, &r));
    TEST_ASSERT_EQUAL_UINT(0u, r.expected_mask);
    TEST_ASSERT_EQUAL_UINT(0u, r.detected_mask);
}

static void test_scenario_detect_mismatch_fails(void) {
    static const char script[] =
        "SEND_1553 rt=3 tr=0 sa=5 wc=1 data=0x1234\n"
        "EXPECT_FAULT parity_error\n"; /* expected but not present */
    bit_report_t r;
    TEST_ASSERT_FALSE(bit_scenario_run_buffer(script, sizeof(script) - 1u, &r));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_scenario_nominal);
    RUN_TEST(test_scenario_bit_flip);
    RUN_TEST(test_scenario_parity_fault);
    RUN_TEST(test_scenario_crc_fault);
    RUN_TEST(test_scenario_timing);
    RUN_TEST(test_scenario_buffer_simple);
    RUN_TEST(test_scenario_detect_mismatch_fails);
    return UNITY_END();
}
