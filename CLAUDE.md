# CLAUDE.md — avionics-bus-bit

Guidance for Claude (or future maintainers) working in this repository.

## What this project is

A MIL-STD-1553 + CAN 2.0A/B **software model** in C11 with a Built-In-Test
(BIT) fault-injection harness. It targets ground-side validation and
embedded-systems prototyping of avionics bus logic — not bit-level line
simulation.

## Scope limits (important — do not "fix" these)

- **MIL-STD-1553:** we simulate at word-level (3-bit sync type + 16-bit
  payload + 1-bit parity). Manchester II line coding is **NOT** simulated.
  Sync is represented as an enum (`MIL1553_SYNC_COMMAND` /
  `MIL1553_SYNC_DATA`).
- **CAN 2.0:** we model ID, RTR, IDE, DLC, data, and CRC-15 validation.
  Bit-stuffing is **NOT** implemented.
- **Timing:** modeled as a boolean `timing_late` flag on words/frames. No
  cycle-accurate simulation.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Toolchain: MinGW-w64 gcc 15.x on Windows, or gcc on Ubuntu.

## Conventions

- Language: **C11** (`-std=c11`), `-Wall -Wextra -Wpedantic -Werror`, plus
  several shadow/conversion warnings. See `cmake/CompilerWarnings.cmake`.
- Strict warnings are INTERFACE-linked to project targets only. Never link
  them to Unity (FetchContent-imported).
- Tests use Unity, fetched via `cmake/FetchDeps.cmake`. Each test file is a
  standalone `main()` that calls `UNITY_BEGIN` / `UNITY_END`.
- Scenario files live under `data/bit_scenarios/`. The scenario parser is in
  `src/bit/scenarios.c`.

## Adding a new fault type

1. Add an enum value to `bit_fault_kind_t` in
   `include/abus/bit/injector.h`.
2. Handle it in both `bit_inject_1553` and `bit_inject_can`.
3. Add a detect flag to `bit_detect_flag_t` in
   `include/abus/bit/report.h` if it produces a distinct observable symptom.
4. Extend `parse_expect_flag` and `bit_detect_flag_name` in
   `src/bit/scenarios.c`.
5. Add a scenario file under `data/bit_scenarios/` and a test in
   `tests/test_bit_scenarios.c`.
