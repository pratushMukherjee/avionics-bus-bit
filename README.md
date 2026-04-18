# avionics-bus-bit

MIL-STD-1553 + CAN 2.0A/B avionics data-bus library in C11 with a
Built-In-Test fault-injection harness.

## What this is

Software model and test harness for two of the canonical avionics buses:

- **MIL-STD-1553**: Bus Controller (BC), Remote Terminal (RT), Bus Monitor
  (BM), command/status/data word encode/decode with odd parity.
- **CAN 2.0A/B**: 11- and 29-bit identifiers, CRC-15 over the classical
  CAN header + data, round-trip TX/RX queues.
- **BIT harness**: deterministic fault injection (bit flip, parity flip,
  CRC corruption, timing violation) driven by a simple scenario text
  format, with `detected_mask` vs `expected_mask` reconciliation.

## Architecture

```
+-------------------+      +------------------+
| apps/abus_cli.exe |      | apps/abus_demo   |
+-------------------+      +------------------+
           \                      /
            v                    v
+--------------------------------------------+
|                libabus (static)            |
|                                            |
|  1553: command, status, data, bus, rt, bm  |
|  can : frame, crc-15, transceiver          |
|  bit : injector, scenarios                 |
|  util: parity, crc, bitops                 |
+--------------------------------------------+
                     |
                     v
             +---------------+
             |  Unity tests  |
             +---------------+
```

## Build (Windows MinGW)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/apps/abus_cli.exe --decode-1553 0x1C45
./build/apps/abus_cli.exe --run-scenario data/bit_scenarios/bit_flip.txt
./build/apps/abus_demo.exe data/bit_scenarios/nominal.txt
```

## Scope limits

- MIL-STD-1553 is modeled at word-level (20 bits: 3-bit sync-type + 16-bit
  payload + 1-bit parity). **Manchester II line coding is not simulated** —
  the sync is a semantic enum, not a bit pattern.
- CAN CRC-15 is computed over the logical bit stream; **bit-stuffing is not
  implemented**.
- Timing faults are represented by a `timing_late` boolean — no cycle-accurate
  simulation.

These limits keep the project focused on framing and BIT semantics — the
parts that matter for embedded SW design reviews — rather than PHY-layer
simulation.
