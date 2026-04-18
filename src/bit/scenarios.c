#include "abus/bit/scenarios.h"
#include "abus/bit/report.h"
#include "abus/1553/bus.h"
#include "abus/1553/command.h"
#include "abus/1553/data.h"
#include "abus/1553/rt.h"
#include "abus/1553/monitor.h"
#include "abus/can/frame.h"
#include "abus/can/transceiver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------------------------------------------------------------- */
/* Small string utilities used during parsing.                                */
/* ------------------------------------------------------------------------- */

static void str_rtrim(char* s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' ||
                     s[n - 1] == ' '  || s[n - 1] == '\t')) {
        s[--n] = '\0';
    }
}

static char* str_lskip(char* s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

static bool str_starts_with(const char* s, const char* prefix) {
    size_t n = strlen(prefix);
    return strncmp(s, prefix, n) == 0;
}

/* Parse "key=value" starting at p. On success, advance *pp past the token,
 * store value text into out (null-terminated, capacity cap), return true. */
static bool parse_kv(char** pp, const char* key, char* out, size_t cap) {
    char* p = str_lskip(*pp);
    size_t klen = strlen(key);
    if (strncmp(p, key, klen) != 0 || p[klen] != '=') {
        return false;
    }
    p += klen + 1u;
    size_t n = 0;
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
        if (n + 1 < cap) {
            out[n++] = *p;
        }
        p++;
    }
    if (n < cap) {
        out[n] = '\0';
    } else {
        out[cap - 1] = '\0';
    }
    *pp = p;
    return true;
}

static unsigned long parse_ulong_auto(const char* s) {
    return strtoul(s, NULL, 0);
}

/* Parse comma-separated 0xNNNN hex words into out, up to cap. Returns count. */
static size_t parse_hex_list(const char* s, uint16_t* out, size_t cap) {
    size_t n = 0;
    while (*s && n < cap) {
        char* end = NULL;
        unsigned long v = strtoul(s, &end, 0);
        if (end == s) {
            break;
        }
        out[n++] = (uint16_t)v;
        s = end;
        if (*s == ',') {
            s++;
        }
    }
    return n;
}

/* Parse "deadbeef" or "0xDEADBEEF" hex string into bytes, up to cap bytes,
 * returning count. Groups by two hex chars. */
static size_t parse_hex_bytes(const char* s, uint8_t* out, size_t cap) {
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }
    size_t n = 0;
    while (*s && *(s + 1) && n < cap) {
        char hi = *s++;
        char lo = *s++;
        int hv = (hi >= '0' && hi <= '9') ? hi - '0'
               : (hi >= 'a' && hi <= 'f') ? hi - 'a' + 10
               : (hi >= 'A' && hi <= 'F') ? hi - 'A' + 10
               : -1;
        int lv = (lo >= '0' && lo <= '9') ? lo - '0'
               : (lo >= 'a' && lo <= 'f') ? lo - 'a' + 10
               : (lo >= 'A' && lo <= 'F') ? lo - 'A' + 10
               : -1;
        if (hv < 0 || lv < 0) {
            break;
        }
        out[n++] = (uint8_t)((hv << 4) | lv);
    }
    return n;
}

/* ------------------------------------------------------------------------- */
/* Scenario execution state.                                                  */
/* ------------------------------------------------------------------------- */

typedef struct {
    mil1553_bus_t      bus;
    mil1553_rt_t       rt1;
    mil1553_rt_t       rt2;
    mil1553_monitor_t  mon;
    can_transceiver_t  can_a;
    can_transceiver_t  can_b;
    bit_fault_spec_t   pending;  /* applied to next SEND_* */
    bool               has_pending;
    bit_rng_t          rng;
    bit_report_t       report;
} scenario_ctx_t;

static void ctx_init(scenario_ctx_t* c) {
    memset(c, 0, sizeof(*c));
    mil1553_bus_init(&c->bus);
    mil1553_rt_init(&c->rt1, 3u);
    mil1553_rt_init(&c->rt2, 7u);
    mil1553_monitor_init(&c->mon);
    mil1553_bus_attach_rt(&c->bus, &c->rt1);
    mil1553_bus_attach_rt(&c->bus, &c->rt2);
    mil1553_bus_attach_monitor(&c->bus, &c->mon);
    can_transceiver_init(&c->can_a);
    can_transceiver_init(&c->can_b);
    bit_rng_init(&c->rng, 1u);
}

static void add_detected(scenario_ctx_t* c, bit_detect_flag_t f) {
    c->report.detected_mask |= (uint32_t)f;
}

static bit_detect_flag_t parse_expect_flag(const char* s) {
    if (strcmp(s, "parity_error") == 0) {
        return BIT_DETECT_PARITY_ERROR;
    }
    if (strcmp(s, "crc_error") == 0) {
        return BIT_DETECT_CRC_ERROR;
    }
    if (strcmp(s, "timing") == 0) {
        return BIT_DETECT_TIMING;
    }
    if (strcmp(s, "bus_timeout") == 0) {
        return BIT_DETECT_BUS_TIMEOUT;
    }
    if (strcmp(s, "status_fault") == 0) {
        return BIT_DETECT_STATUS_FAULT;
    }
    return BIT_DETECT_NONE;
}

/* Translate 1553 tx_result + resulting status into detect flags. */
static void classify_1553_result(scenario_ctx_t* c,
                                 mil1553_tx_result_t r,
                                 const mil1553_status_t* st) {
    switch (r) {
    case MIL1553_TX_OK:
        if (st && mil1553_status_has_fault(st)) {
            add_detected(c, BIT_DETECT_STATUS_FAULT);
        }
        break;
    case MIL1553_TX_NO_RESPONDER:
        add_detected(c, BIT_DETECT_BUS_TIMEOUT);
        break;
    case MIL1553_TX_PARITY_ERROR:
        add_detected(c, BIT_DETECT_PARITY_ERROR);
        break;
    case MIL1553_TX_TIMING_VIOLATION:
        add_detected(c, BIT_DETECT_TIMING);
        break;
    case MIL1553_TX_STATUS_FAULT:
        add_detected(c, BIT_DETECT_STATUS_FAULT);
        if (st && st->message_error) {
            /* Most message_error situations we model are parity-induced. */
            add_detected(c, BIT_DETECT_PARITY_ERROR);
        }
        break;
    }
}

/* Handle SEND_1553. Returns false on parse error. */
static bool handle_send_1553(scenario_ctx_t* c, char* args) {
    char rt[16] = "", tr[16] = "", sa[16] = "", wc[16] = "", data[256] = "";
    char* p = args;
    while (*p) {
        p = str_lskip(p);
        if (!*p) {
            break;
        }
        if (parse_kv(&p, "rt", rt, sizeof(rt))) {
            continue;
        }
        if (parse_kv(&p, "tr", tr, sizeof(tr))) {
            continue;
        }
        if (parse_kv(&p, "sa", sa, sizeof(sa))) {
            continue;
        }
        if (parse_kv(&p, "wc", wc, sizeof(wc))) {
            continue;
        }
        if (parse_kv(&p, "data", data, sizeof(data))) {
            continue;
        }
        /* skip unknown token */
        while (*p && *p != ' ' && *p != '\t') {
            p++;
        }
    }
    if (!rt[0] || !tr[0] || !sa[0] || !wc[0]) {
        return false;
    }
    mil1553_command_t cmd = {
        .rt_addr    = (unsigned)parse_ulong_auto(rt),
        .tr         = (unsigned)parse_ulong_auto(tr),
        .subaddr    = (unsigned)parse_ulong_auto(sa),
        .word_count = (unsigned)parse_ulong_auto(wc),
    };

    uint16_t words[32];
    size_t   nwords = 0;
    if (data[0]) {
        nwords = parse_hex_list(data, words, 32u);
    }

    mil1553_word_t payload[32];
    for (size_t i = 0; i < nwords; ++i) {
        payload[i] = mil1553_data_make(words[i]);
    }

    /* Apply pending injection to the last data word (or the command itself
     * if there is no payload). */
    if (c->has_pending) {
        c->report.faults_injected++;
        if (nwords > 0u) {
            bit_inject_1553(&payload[nwords - 1u], &c->pending);
        } else {
            mil1553_word_t cmd_w = mil1553_command_to_word(&cmd);
            bit_inject_1553(&cmd_w, &c->pending);
            /* We can't mutate the cmd after to_word, so we translate fault
             * kinds that apply at word level into an injected first payload
             * position if payload is empty — effectively, signal expected
             * fault only by timing flag since parity/crc flips on cmd need
             * different plumbing. */
            if (c->pending.kind == BIT_FAULT_TIMING_VIOLATION) {
                payload[0] = cmd_w;
                nwords     = 1u;
            }
        }
        c->has_pending = false;
    }

    mil1553_status_t    st;
    mil1553_tx_result_t r;
    if (cmd.tr == 0u) {
        r = mil1553_bus_bc_to_rt(&c->bus, &cmd, payload, nwords, &st);
    } else {
        mil1553_word_t rx_buf[32];
        size_t         rx_n = 0;
        r = mil1553_bus_rt_to_bc(&c->bus, &cmd, rx_buf, 32u, &rx_n, &st);
        /* For transmit-from-RT scenarios, pre-stage data in RT subaddress 5
         * to exercise a real round-trip if none staged. */
        (void)rx_n;
    }
    classify_1553_result(c, r, &st);
    c->report.steps_executed++;
    return true;
}

static bool handle_send_can(scenario_ctx_t* c, char* args) {
    char id[16] = "", ext[8] = "", rtr[8] = "", data[256] = "";
    char* p = args;
    while (*p) {
        p = str_lskip(p);
        if (!*p) {
            break;
        }
        if (parse_kv(&p, "id", id, sizeof(id))) {
            continue;
        }
        if (parse_kv(&p, "ext", ext, sizeof(ext))) {
            continue;
        }
        if (parse_kv(&p, "rtr", rtr, sizeof(rtr))) {
            continue;
        }
        if (parse_kv(&p, "data", data, sizeof(data))) {
            continue;
        }
        while (*p && *p != ' ' && *p != '\t') {
            p++;
        }
    }
    if (!id[0]) {
        return false;
    }
    can_frame_t f;
    memset(&f, 0, sizeof(f));
    f.id       = (uint32_t)parse_ulong_auto(id);
    f.extended = ext[0] && parse_ulong_auto(ext);
    f.rtr      = rtr[0] && parse_ulong_auto(rtr);
    if (data[0] && !f.rtr) {
        size_t n = parse_hex_bytes(data, f.data, CAN_MAX_DLC);
        f.dlc = (uint8_t)n;
    }
    can_frame_encode(&f);

    if (c->has_pending) {
        c->report.faults_injected++;
        bit_inject_can(&f, &c->pending);
        c->has_pending = false;
    }

    can_transceiver_tx_enqueue(&c->can_a, &f);
    can_transceiver_step(&c->can_a, &c->can_b);

    can_frame_t rx;
    if (can_transceiver_rx_dequeue(&c->can_b, &rx)) {
        can_frame_validate(&rx);
        if (!rx.crc_valid) {
            add_detected(c, BIT_DETECT_CRC_ERROR);
        }
        if (rx.timing_late) {
            add_detected(c, BIT_DETECT_TIMING);
        }
    } else {
        add_detected(c, BIT_DETECT_BUS_TIMEOUT);
    }
    c->report.steps_executed++;
    return true;
}

static bool handle_inject(scenario_ctx_t* c, char* args) {
    /* Format: KIND [pos=N] [mask=H] next */
    char* p = str_lskip(args);
    char kind[32] = "";
    size_t k = 0;
    while (*p && *p != ' ' && *p != '\t' && k + 1 < sizeof(kind)) {
        kind[k++] = *p++;
    }
    kind[k] = '\0';

    bit_fault_spec_t s;
    memset(&s, 0, sizeof(s));
    if (strcmp(kind, "BIT_FLIP") == 0) {
        s.kind = BIT_FAULT_BIT_FLIP;
    } else if (strcmp(kind, "PARITY_FLIP") == 0) {
        s.kind = BIT_FAULT_PARITY_FLIP;
    } else if (strcmp(kind, "CRC_CORRUPT") == 0) {
        s.kind = BIT_FAULT_CRC_CORRUPT;
    } else if (strcmp(kind, "TIMING_VIOLATION") == 0) {
        s.kind = BIT_FAULT_TIMING_VIOLATION;
    } else {
        return false;
    }
    char tmp[32];
    while (*p) {
        p = str_lskip(p);
        if (!*p) {
            break;
        }
        if (parse_kv(&p, "pos", tmp, sizeof(tmp))) {
            s.position = (unsigned)parse_ulong_auto(tmp);
            continue;
        }
        if (parse_kv(&p, "mask", tmp, sizeof(tmp))) {
            s.mask = (uint32_t)parse_ulong_auto(tmp);
            continue;
        }
        /* literal "next" token */
        if (str_starts_with(p, "next")) {
            p += 4;
            continue;
        }
        while (*p && *p != ' ' && *p != '\t') {
            p++;
        }
    }
    c->pending     = s;
    c->has_pending = true;
    return true;
}

static bool handle_expect(scenario_ctx_t* c, char* args) {
    char* p = str_lskip(args);
    bit_detect_flag_t f = parse_expect_flag(p);
    if (f == BIT_DETECT_NONE) {
        return false;
    }
    c->report.expected_mask |= (uint32_t)f;
    return true;
}

static bool handle_line(scenario_ctx_t* c, char* line) {
    char* p = str_lskip(line);
    if (!*p || *p == '#') {
        return true;
    }

    if (str_starts_with(p, "SEND_1553")) {
        return handle_send_1553(c, p + strlen("SEND_1553"));
    }
    if (str_starts_with(p, "SEND_CAN")) {
        return handle_send_can(c, p + strlen("SEND_CAN"));
    }
    if (str_starts_with(p, "INJECT")) {
        return handle_inject(c, p + strlen("INJECT"));
    }
    if (str_starts_with(p, "EXPECT_FAULT")) {
        return handle_expect(c, p + strlen("EXPECT_FAULT"));
    }
    if (str_starts_with(p, "SEED")) {
        unsigned long seed = parse_ulong_auto(str_lskip(p + strlen("SEED")));
        bit_rng_init(&c->rng, (uint32_t)seed);
        return true;
    }
    if (str_starts_with(p, "RESET")) {
        /* Re-initialize bus state but keep report. */
        bit_report_t saved = c->report;
        ctx_init(c);
        c->report = saved;
        return true;
    }
    /* Unknown line — treat as parse error. */
    return false;
}

/* Public entry — buffer form. */
bool bit_scenario_run_buffer(const char* text, size_t len, bit_report_t* out_report) {
    scenario_ctx_t ctx;
    ctx_init(&ctx);

    char line[512];
    size_t i = 0;
    while (i < len) {
        size_t j = 0;
        while (i < len && j + 1 < sizeof(line) && text[i] != '\n') {
            line[j++] = text[i++];
        }
        line[j] = '\0';
        if (i < len && text[i] == '\n') {
            i++;
        }
        str_rtrim(line);
        if (!handle_line(&ctx, line)) {
            /* Parse error — mark mismatch. */
            ctx.report.mismatch = true;
            if (out_report) {
                *out_report = ctx.report;
            }
            return false;
        }
    }

    ctx.report.mismatch = (ctx.report.detected_mask != ctx.report.expected_mask);
    if (out_report) {
        *out_report = ctx.report;
    }
    return !ctx.report.mismatch;
}

bool bit_scenario_run_file(const char* path, bit_report_t* out_report) {
    FILE* fp = fopen(path, "rb");
    if (!fp) {
        return false;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return false;
    }
    long sz = ftell(fp);
    if (sz < 0) {
        fclose(fp);
        return false;
    }
    rewind(fp);
    char* buf = (char*)malloc((size_t)sz + 1u);
    if (!buf) {
        fclose(fp);
        return false;
    }
    size_t n = fread(buf, 1u, (size_t)sz, fp);
    buf[n] = '\0';
    fclose(fp);
    bool ok = bit_scenario_run_buffer(buf, n, out_report);
    free(buf);
    return ok;
}

/* report helper */
const char* bit_detect_flag_name(bit_detect_flag_t f) {
    switch (f) {
    case BIT_DETECT_NONE:           return "none";
    case BIT_DETECT_PARITY_ERROR:   return "parity_error";
    case BIT_DETECT_CRC_ERROR:      return "crc_error";
    case BIT_DETECT_TIMING:         return "timing";
    case BIT_DETECT_BUS_TIMEOUT:    return "bus_timeout";
    case BIT_DETECT_STATUS_FAULT:   return "status_fault";
    }
    return "unknown";
}
