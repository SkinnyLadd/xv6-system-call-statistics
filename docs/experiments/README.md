# System call statistics experiment results

CS-333 Module 17, 18 December 2026

All 42 workload invocations matched the predicted syscall counts exactly.
The result held for three sweeps with one guest CPU and three sweeps with
three guest CPUs. All nine correctness cases passed at the start of each
of the six boots.

## Method

Codex built project commit `9a6b5ff2ecce3b53bcb3876be5d458918709232a`
in a temporary checkout on Linux Mint 22.1, using RISC-V GCC 13.2.0 and QEMU
8.2.2. Each sweep started a new QEMU session with `make qemu CPUS=1` or
`make qemu CPUS=3`. After `sysstattest` passed, each command ran in a fresh
process at the xv6 prompt. Expected counts were calculated independently
and checked against the observed values and the command's verdict. See
the [environment record](environment.txt), [console logs](logs/) and
[reproduction steps](#reproduce-the-sweep).

## Reproduce the sweep

Build the measured revision with `make clean` and `make kernel/kernel fs.img`.
Start `make qemu CPUS=1`, run `sysstattest` and check for zero failures.
Run `sysstat N` once for each size in the table below, in order. Record
the four rows and verdict for each command, then exit QEMU with Ctrl+A, X.
Repeat for three boots per CPU setting, using `CPUS=3` for the second set.
Compare the observed counts with `2N`, `N`, `1` and `3N + 1` respectively.

## Workload counts

Each tuple lists the increases for getpid, uptime, sysstat and the total,
in that order. The observed tuple was the same in all six sweeps.

| Iterations | Expected | Observed in each sweep |
| ---: | --- | --- |
| 0 | (0, 0, 1, 1) | (0, 0, 1, 1) |
| 1 | (2, 1, 1, 4) | (2, 1, 1, 4) |
| 5 | (10, 5, 1, 16) | (10, 5, 1, 16) |
| 10 | (20, 10, 1, 31) | (20, 10, 1, 31) |
| 100 | (200, 100, 1, 301) | (200, 100, 1, 301) |
| 1000 | (2000, 1000, 1, 3001) | (2000, 1000, 1, 3001) |
| 10000 | (20000, 10000, 1, 30001) | (20000, 10000, 1, 30001) |

The maximum absolute error was zero for each of the four rows. Every
workload passed the command's check that all other counters stayed
unchanged. The plot shows the whole sweep and a detail view near zero.
The six observations at each size coincide. The CSV keeps all 168
individual comparisons. [Plot](syscall-counts.pdf) · [Workload CSV](counts.csv)

Each loop adds two getpid calls and one uptime call. Dispatch counts the
first snapshot query before copying the baseline, so that query cancels
when the command subtracts the baseline. The final query contributes one
call, including at zero iterations. The total therefore follows `3N + 1`.
The command prints after both snapshots, which keeps its output writes
outside the measured interval.

## Failed calls and process isolation

The [attempts probe](attempts.c) used separate intervals for three
`getpid()` calls and three `close(-1)` calls. On both CPU settings, all
three getpid calls returned PID 3 and all three close calls returned -1.
In each interval, the target counter rose by three and the sysstat
counter rose by one. Every other counter was unchanged. The result
demonstrates that dispatch counts registered calls before their handlers
determine success or failure. [Probe CSV](attempts.csv)

T04 showed a fresh child saw only its first query. In T05 the parent added
three getpid calls while the child recorded 100, with the expected fork,
wait and query counts in the appropriate process. T09 repeated the fresh
child check across 65 sequential allocations, exercising slot reuse. T08
confirmed that the child kept its five getpid calls across exec and could
read them in the new program image. These cases support keeping counters
in each process slot and clearing them on allocation.

To reproduce the failed-call comparison, copy `attempts.c` to
`user/attempts.c` in a throwaway checkout of the measured commit. Add
`$U/_attempts` to `UPROGS` in its Makefile. Build and run `attempts` at
the xv6 prompt under both CPU settings. The probe prints after its final
snapshot and exits with status 1 on a mismatch.

## Storage cost and limits

Using `riscv64-unknown-elf-nm -S --radix=d kernel/kernel` with both
builds, the `proc` symbol was 23,040 bytes at upstream commit
`fa2ddcb7ca87a77af579380a6eafd5aff163b44f` and 35,328 bytes in the Module 17
build. The observed increase of 12,288 bytes (12 KiB) across 64 slots
equals 192 bytes per slot, matching 24 counters at eight bytes each.
Both builds used the same RISC-V toolchain. [Symbol output](storage.txt)

Updating one counter is constant work. Zeroing or copying the array takes
work proportional to the number of slots in the array. The measurements
cover counts and storage size. They establish neither elapsed time nor
latency overhead. Counts represent attempts, the snapshot is limited to
the caller, and process history disappears on reclamation.
