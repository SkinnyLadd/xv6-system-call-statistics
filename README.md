# xv6 System Call Statistics

CS-333 Operating Systems semester project, NUST SEECS, Fall 2026.

## Team

BSCS-14C | Gp-C1 | Module 17

| Name | CMS ID |
| --- | --- |
| Muhammad Hamza Malik | 503376 |
| Ahsan Adil | 523193 |

## Source baseline and verified results

The team based this submission on MIT xv6-RISC-V at
[`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f).
The measured Module 17 implementation is at project commit
[`9a6b5ff2ecce3b53bcb3876be5d458918709232a`](https://github.com/SkinnyLadd/xv6-system-call-statistics/commit/9a6b5ff2ecce3b53bcb3876be5d458918709232a).
The standalone build uses syscall ID 23. Course revision approval and
an ID allocation for class-wide integration have yet to be confirmed.

All nine `sysstattest` cases and all 75 upstream `usertests` passed with
one and three guest CPUs. The 42 controlled workload runs matched the
predicted counts exactly. See the [experiment results](docs/experiments/README.md).

## Module 17 scope

- Maintain per-process system call counters.
- Provide a `sysstat` interface and controlled workload.
- Define failed-call and fork policies.
- Verify counts and explain process isolation and syscall dispatch.

## Build and run on Linux

The baseline was built on Linux Mint 22.1 (x86-64) with GNU Make 4.3,
host GCC 13.3.0, `riscv64-unknown-elf-gcc` 13.2.0, RISC-V binutils 2.42
and QEMU 8.2.2. The Makefile requires QEMU 7.2 or newer.

On Linux Mint 22.1, install any missing build tools with

```sh
sudo apt update
sudo apt install build-essential gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc bc perl
```

From the repository root, start a clean build and boot xv6. `make clean`
removes the previous `fs.img`, including any files you created inside xv6.

```sh
make clean
make qemu
```

At the xv6 `$` prompt, run each command separately.

```sh
ls
echo hello
sysstat 0
sysstat 5
sysstat 1000
sysstattest
usertests
```

Expect a directory listing, `hello`, workload totals of 1, 16 and 3001,
`sysstattest: 0 failures`, and `ALL TESTS PASSED` from `usertests`.
The full upstream suite takes several minutes. To quit QEMU, press
**Ctrl+A**, release both keys, then press **X**. The default is three CPUs.
To repeat these checks with a single CPU, quit the first VM and start
`make qemu CPUS=1`. For automated checks on Linux,
quit QEMU first. Each command recreates `fs.img`.

```sh
./test-xv6.py sysstat
./test-xv6.py usertests
./test-xv6.py crash
```

## Run the workload

At the xv6 prompt, run `sysstat [iterations]`. The default is 5. Use one
unsigned decimal argument from 0 through 10000. The command measures its
own process, so previous shell commands do not contribute.

```text
$ sysstat
Iterations: 5
Call    Expected        Actual
getpid  10              10
uptime  5               5
sysstat 1               1
Total   16              16
PASS
```

Each iteration calls `getpid` twice and `uptime` once. The initial query
is already in the baseline, so the final query adds one call even for
`sysstat 0`. The command checks every counter and exits with status 0 on
a match or 1 for invalid input, a failed query or any mismatch.

## Read the calling process's counters

In an xv6 user program, include `kernel/types.h`, `kernel/syscall.h`,
`kernel/sysstat.h` and `user/user.h` in that order.

```c
struct syscall_stats snapshot;
if (sysstat(&snapshot) < 0)
  exit(1);
printf("getpid calls: %lu\n", snapshot.counts[SYS_getpid]);
```

`sysstat` returns 0 after copying a snapshot, or -1 for an invalid
destination. Discard the buffer on failure. The unsigned 64-bit counters
record registered calls before their handlers run, including failed attempts
and the query itself. A query leaves the counters intact. A child starts
at zero on fork, and exec preserves the process's counters.

Run `sysstattest` at the xv6 prompt. Expect nine passes followed by
`sysstattest: 0 failures`. The tests compare every counter and cover known
and failed calls, invalid destinations, repeated snapshots, and process
counters across fork, exec and slot reuse. The program exits with status 1
if a test fails.

## Source and attribution

MIT's [LICENSE](LICENSE) and [upstream README](README) are included.
The Makefile copies the upstream README into the xv6 filesystem.
OpenAI Codex assisted with the baseline import, syscall implementation,
tests, verification and documentation.

## References

- [Final report (PDF)](docs/CS333_Gp-C1_M17.pdf)
- [Development plan](docs/DEVELOPMENT_PLAN.md)
- [Demo and viva guide](docs/DEMO_GUIDE.md)
- [Project handout](references/CS333_Project_Handout.docx)
- [MIT xv6-RISC-V](https://github.com/mit-pdos/xv6-riscv)
- [xv6 book](https://github.com/mit-pdos/xv6-riscv-book)
- [Development conventions](CONVENTIONS.md)
