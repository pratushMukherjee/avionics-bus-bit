# avionics-bus-bit — project plan

## Goal

Demonstrate embedded avionics bus competency for an LRASM-style Embedded SW
Engineer role: MIL-STD-1553 framing, CAN 2.0 framing with CRC-15, and a
Built-In-Test (BIT) harness that injects deterministic faults and asserts
detection.

## Phases

1. **Project skeleton.** CMake C11, `.gitignore`, FetchContent Unity, Ubuntu
   CI job.
2. **Utilities.** `parity`, `crc` (CRC-15 bit-serial + CRC-16-CCITT),
   `bitops` (field get/set, popcount, toggle).
3. **MIL-STD-1553 word types.** Command, status, data word encode/decode with
   odd-parity KAT vectors.
4. **MIL-STD-1553 bus simulation.** Bus Controller, multi-RT, Bus Monitor;
   round-trip transaction tests + broadcast receive.
5. **CAN 2.0A/B.** Frame struct + CRC-15 computed over SOF + ID + RTR +
   IDE + r0 + DLC + data. 2.0A (11-bit) and 2.0B (29-bit) covered. Known
   bitwise vector and single-bit-flip detection tests.
6. **BIT injector.** Five fault kinds (bit flip, parity flip, CRC corrupt,
   timing violation, none) with a seeded xorshift RNG for determinism.
7. **Scenario parser + 5 seed scenarios.** Text-based directives, `INJECT …
   next`, `EXPECT_FAULT …`. Parser tallies detected vs expected.
8. **CLI + demo + end-to-end test.** `abus_cli` encodes/decodes and runs
   scenarios; `abus_demo` runs a scripted BC+RT+BM demo. End-to-end test
   streams >=1000 monitor words and asserts no spurious faults.

## Scope limits (see README and CLAUDE.md)

- No Manchester II line coding in the 1553 model.
- No bit-stuffing in the CAN model.
- No cycle-accurate timing — only a `timing_late` boolean.

## Acceptance

- `ctest --output-on-failure` exits 0 on MinGW/Windows.
- 40+ tests across 12 test binaries.
- Clean git tree; phased commits.
