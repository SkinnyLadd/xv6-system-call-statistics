# Reproducing the measurements

The [tested revision](https://github.com/SkinnyLadd/xv6-system-call-statistics/commit/9a6b5ff2ecce3b53bcb3876be5d458918709232a)
was measured on 18 December 2026. See the [toolchain record](environment.txt)
and [build instructions](../../README.md).

## Workload sweep

1. Run `make clean`, then `make kernel/kernel fs.img` on Linux.
2. Boot with `make qemu CPUS=1`. Run `sysstattest` and check for zero failures.
3. Run `sysstat N` for N = 0, 1, 5, 10, 100, 1000 and 10000 in order.
4. Check getpid, uptime, sysstat and total against 2N, N, 1 and 3N + 1.
5. Exit with Ctrl+A, then X. Use three separate boots per CPU setting,
   repeating the procedure with `make qemu CPUS=3`.

The [console logs](logs/) and [counts](counts.csv) cover 42 invocations.
All 168 comparisons matched. The program also checks for unexpected counters.

## Failed calls

In a disposable copy, copy [attempts.c](attempts.c) to `user/attempts.c` and
add `$U/_attempts` to the Makefile's `UPROGS` list. Rebuild and run `attempts`
inside xv6 with one and three CPUs. Compare the [probe output](attempts.csv)
with the [one-CPU](logs/attempts-cpu1.txt) and [three-CPU](logs/attempts-cpu3.txt)
logs. Three successful getpid calls and three failed close calls each
increased their respective counter by three.

## Storage

Build both the upstream revision and the measured project with the same
toolchain. In each tree, run `riscv64-unknown-elf-nm -S --radix=d kernel/kernel`
and compare the size of `proc`. The [recorded sizes](storage.txt) differ
by 12,288 bytes, or 192 bytes per process slot.
