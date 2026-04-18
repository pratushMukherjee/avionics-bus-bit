/* abus_demo — runs a scripted BC + 2 RTs + BM demo, then (optionally)
 * runs a scenario file supplied as argv[1]. */

#include "abus/1553/bus.h"
#include "abus/1553/data.h"
#include "abus/1553/rt.h"
#include "abus/1553/monitor.h"
#include "abus/bit/scenarios.h"

#include <stdio.h>
#include <string.h>

static void scripted_traffic(void) {
    mil1553_bus_t     bus;
    mil1553_rt_t      rt3, rt7;
    mil1553_monitor_t mon;

    mil1553_bus_init(&bus);
    mil1553_rt_init(&rt3, 3u);
    mil1553_rt_init(&rt7, 7u);
    mil1553_monitor_init(&mon);

    mil1553_bus_attach_rt(&bus, &rt3);
    mil1553_bus_attach_rt(&bus, &rt7);
    mil1553_bus_attach_monitor(&bus, &mon);

    /* BC -> RT3 receive: 3 data words on subaddress 5 */
    {
        mil1553_command_t cmd = { .rt_addr = 3u, .tr = 0u, .subaddr = 5u, .word_count = 3u };
        mil1553_word_t p[3] = {
            mil1553_data_make(0x1111u),
            mil1553_data_make(0x2222u),
            mil1553_data_make(0x3333u),
        };
        mil1553_status_t st;
        mil1553_tx_result_t r = mil1553_bus_bc_to_rt(&bus, &cmd, p, 3u, &st);
        printf("BC->RT3 wc=3 result=%d rt=%u\n", (int)r, st.rt_addr);
    }

    /* BC <- RT3 transmit subaddress 5, 3 words */
    {
        mil1553_command_t cmd = { .rt_addr = 3u, .tr = 1u, .subaddr = 5u, .word_count = 3u };
        mil1553_word_t buf[3];
        size_t n = 0;
        mil1553_status_t st;
        mil1553_tx_result_t r = mil1553_bus_rt_to_bc(&bus, &cmd, buf, 3u, &n, &st);
        printf("RT3->BC wc=3 result=%d rx=%zu 0x%04X 0x%04X 0x%04X\n",
               (int)r, n,
               n > 0 ? buf[0].payload : 0u,
               n > 1 ? buf[1].payload : 0u,
               n > 2 ? buf[2].payload : 0u);
    }

    /* Broadcast receive to all RTs */
    {
        mil1553_command_t cmd = { .rt_addr = 31u, .tr = 0u, .subaddr = 6u, .word_count = 1u };
        mil1553_word_t w = mil1553_data_make(0xABCDu);
        mil1553_status_t st;
        (void)mil1553_bus_bc_to_rt(&bus, &cmd, &w, 1u, &st);
    }

    printf("bus: tx=%u faults=%u timeouts=%u mon=%zu\n",
           bus.transactions, bus.faults, bus.timeouts,
           mil1553_monitor_count(&mon));
}

int main(int argc, char** argv) {
    scripted_traffic();

    if (argc >= 2) {
        bit_report_t rep;
        bool ok = bit_scenario_run_file(argv[1], &rep);
        printf("scenario %s: %s detected=0x%08X expected=0x%08X\n",
               argv[1], ok ? "PASS" : "FAIL", rep.detected_mask, rep.expected_mask);
        return ok ? 0 : 1;
    }
    return 0;
}
