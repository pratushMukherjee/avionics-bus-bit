/* abus_cli — thin CLI over the library.
 *
 * Supported modes:
 *   abus_cli --decode-1553 0xHHHH                    — decode command/status word
 *   abus_cli --encode-1553-cmd rt tr sa wc           — encode and print command word
 *   abus_cli --decode-can id data                    — compute CRC-15 for a CAN 2.0A frame
 *   abus_cli --run-scenario <path>                   — run a BIT scenario file
 */

#include "abus/1553/command.h"
#include "abus/1553/status.h"
#include "abus/1553/data.h"
#include "abus/util/parity.h"
#include "abus/can/frame.h"
#include "abus/can/crc.h"
#include "abus/bit/scenarios.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void) {
    fprintf(stderr,
        "Usage:\n"
        "  abus_cli --decode-1553 0xHHHH\n"
        "  abus_cli --encode-1553-cmd RT TR SA WC\n"
        "  abus_cli --decode-can ID HEX_DATA\n"
        "  abus_cli --run-scenario PATH\n");
    return 2;
}

static int cmd_decode_1553(const char* hex) {
    unsigned long v = strtoul(hex, NULL, 0);
    uint16_t payload = (uint16_t)v;
    mil1553_command_t c = mil1553_command_decode(payload);
    mil1553_status_t  s = mil1553_status_decode(payload);
    unsigned parity_bit = abus_parity_odd16(payload);

    printf("Word 0x%04X (parity=%u)\n", payload, parity_bit);
    printf("  As COMMAND: rt=%u tr=%u sa=%u wc=%u  mode=%s broadcast=%s\n",
           c.rt_addr, c.tr, c.subaddr, c.word_count,
           mil1553_command_is_mode(&c) ? "yes" : "no",
           mil1553_command_is_broadcast(&c) ? "yes" : "no");
    printf("  As STATUS : rt=%u ME=%d SR=%d BCR=%d BUSY=%d SSF=%d DBCA=%d TF=%d\n",
           s.rt_addr,
           s.message_error, s.service_request, s.broadcast_cmd_received,
           s.busy, s.subsystem_flag, s.dyn_bus_ctrl_accept, s.terminal_flag);
    return 0;
}

static int cmd_encode_1553_cmd(int argc, char** argv) {
    if (argc < 6) {
        return usage();
    }
    mil1553_command_t c = {
        .rt_addr    = (unsigned)strtoul(argv[2], NULL, 0),
        .tr         = (unsigned)strtoul(argv[3], NULL, 0),
        .subaddr    = (unsigned)strtoul(argv[4], NULL, 0),
        .word_count = (unsigned)strtoul(argv[5], NULL, 0),
    };
    uint16_t w = mil1553_command_encode(&c);
    unsigned p = abus_parity_odd16(w);
    printf("command word = 0x%04X parity=%u\n", w, p);
    return 0;
}

static int cmd_decode_can(int argc, char** argv) {
    if (argc < 4) {
        return usage();
    }
    can_frame_t f;
    memset(&f, 0, sizeof(f));
    f.id = (uint32_t)strtoul(argv[2], NULL, 0);
    const char* hex = argv[3];
    if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
        hex += 2;
    }
    while (*hex && *(hex + 1) && f.dlc < CAN_MAX_DLC) {
        char b[3] = { hex[0], hex[1], '\0' };
        f.data[f.dlc++] = (uint8_t)strtoul(b, NULL, 16);
        hex += 2;
    }
    f.extended = (f.id > 0x7FFu);
    can_frame_encode(&f);
    printf("CAN id=0x%X ext=%d dlc=%u crc=0x%04X\n",
           f.id, f.extended ? 1 : 0, f.dlc, f.crc);
    return 0;
}

static int cmd_run_scenario(const char* path) {
    bit_report_t r;
    bool ok = bit_scenario_run_file(path, &r);
    printf("scenario: %s\n", ok ? "PASS" : "FAIL");
    printf("  steps=%u injected=%u\n", r.steps_executed, r.faults_injected);
    printf("  detected=0x%08X expected=0x%08X\n", r.detected_mask, r.expected_mask);
    return ok ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        return usage();
    }
    if (strcmp(argv[1], "--decode-1553") == 0 && argc >= 3) {
        return cmd_decode_1553(argv[2]);
    }
    if (strcmp(argv[1], "--encode-1553-cmd") == 0) {
        return cmd_encode_1553_cmd(argc, argv);
    }
    if (strcmp(argv[1], "--decode-can") == 0) {
        return cmd_decode_can(argc, argv);
    }
    if (strcmp(argv[1], "--run-scenario") == 0 && argc >= 3) {
        return cmd_run_scenario(argv[2]);
    }
    return usage();
}
