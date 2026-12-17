# microgrid-sched-c

**OS-Inspired Priority & Deadline-Aware Solar Microgrid Scheduler (DAPEPS) in C11**

![CI](https://github.com/Georgi176/microgrid-sched-c/actions/workflows/ci.yml/badge.svg)

## Problem & Motivation

Rural clinics, vaccine cold-chains, and off-grid villages rely on small solar+battery microgrids that suffer cascading blackouts during cloud cover or evening peaks because non-essential loads drain the shared battery before life-critical equipment.

## Architectural Innovation

`microgrid-sched-c` applies **real-time OS CPU scheduling principles (Strict Priority + Earliest Deadline First)** to physical energy distribution via **DAPEPS (Deadline-Aware Priority Energy-Packet Scheduling)**:

1. **Hard Life-Support Battery Partitioning**: Reserves a configurable SoC floor (`life_reserve_pct`) strictly for `TIER_0_LIFE_SUPPORT` (vaccine refrigerators, oxygen concentrators). Lower-tier loads can never draw below this floor.
2. **Tiered EDF Load Arbitration**: Within each criticality tier, loads are arbitrated by earliest deadline (`deadline_ticks`), ensuring urgent infrastructure tasks (e.g., water pumping before nightfall) finish ahead of deferrable loads.
3. **Zero-Allocation Embedded Footprint**: Pure C11 with bounded static tables suitable for bare-metal inverter controllers.

## Build & Verify

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/microgrid-sched
```

Compiled with `-std=c11 -Wall -Wextra -Wpedantic -Werror`, verified with `cppcheck` and `Valgrind` (0 leaks).
