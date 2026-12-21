# xv6 System Call Statistics

CS-333 Operating Systems, NUST SEECS | Fall 2026 | BSCS-14C | Gp-C1 | Module 17

| Team member | CMS ID |
| --- | --- |
| Muhammad Hamza Malik | 503376 |
| Ahsan Adil | 523193 |

Each xv6 process keeps its own system call counters. The `sysstat` command
measures a known workload in its own process and checks every counter.

## Build on Linux

The experiments used [MIT xv6-RISC-V](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f)
at `fa2ddcb7ca87a77af579380a6eafd5aff163b44f` on Linux Mint 22.1 (x86-64)
with Make 4.3, GCC 13.3.0, RISC-V GCC 13.2.0, binutils 2.42 and QEMU 8.2.2.

Install the tools on Linux Mint 22.1 or Ubuntu 24.04. QEMU 7.2 or later is required.

```sh
sudo apt update
sudo apt install build-essential gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc bc perl python3 procps
```

From the extracted source directory, build and boot xv6. Cleaning removes
the previous filesystem image and any files created inside it.

```sh
make clean
make qemu
```

## Run inside xv6

At the `$` prompt, run `sysstat [iterations]`. The default is 5.
The command accepts one decimal number from 0 through 10000.

```text
$ sysstat 5
Iterations: 5
Call    Expected        Actual
getpid  10              10
uptime  5               5
sysstat 1               1
Total   16              16
PASS
```

Each iteration calls `getpid` twice and `uptime` once. The command subtracts
its initial snapshot from its final snapshot before printing. The last query
adds one call, so the total is `3N + 1`. Try `sysstat 0` and `sysstat 1000`
for totals of 1 and 3001. Invalid input, a failed query or a mismatch exits
with status 1.

## Accounting rules

`int sysstat(struct syscall_stats *out)` copies the caller's 64-bit counters
to user memory. It returns 0 on success or -1 on failure. Discard the buffer
on failure. The standalone build uses syscall number 23.

| Event | Effect |
| --- | --- |
| Registered call | Count once before dispatch, including failed attempts and the query itself. |
| Unknown number | Reject without counting. |
| Fork | Charge the parent and start the child at zero. |
| Exec | Preserve the process counters. |
| Slot reuse | Clear all counters on allocation. |

## Verify

Run `sysstattest` inside xv6. Expect nine passes and `sysstattest: 0 failures`.
Exit QEMU with **Ctrl+A**, then **X**. Use `make qemu CPUS=1` to repeat with
one CPU instead of the default three.

From the Linux shell, run the automated checks with QEMU closed.
Each command recreates the filesystem image.

```sh
./test-xv6.py sysstat
./test-xv6.py usertests
./test-xv6.py crash
```

All 42 [workload measurements](docs/experiments/README.md) matched predictions.
The team recorded nine module cases, 75 upstream cases and three crash-recovery
cases passing on both CPU configurations.

## Attribution

[MIT's original README](README) is part of the xv6 filesystem image.
See the [license](LICENSE) and [xv6 book](https://github.com/mit-pdos/xv6-riscv-book).
OpenAI Codex assisted with implementation and automated testing.
