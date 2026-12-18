# System call statistics development plan

CS-333 Operating Systems | Fall 2026 | BSCS-14C | Gp-C1 | Module 17

**Team baseline.** Use MIT xv6-RISC-V at
[`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f).
We chose the tip of `riscv` on 17 December to align with fresh class checkouts.
Keep the SHA fixed so we can compare the same tests before and after Module 17.
The handout does not name a commit. Instructor approval and the class-wide
syscall allocation are still unconfirmed.

## Scope

Module 17 records each process's own syscall attempts. The shell runs
commands in separate processes, so the demo generates its workload in
the same process that requests the snapshots. See the [README](../README.md)
for build instructions, command syntax and the public API.

## How accounting works

```text
user call -> stub loads a7 -> ecall -> usertrap() -> syscall()
    -> validate number and handler -> increment current process counter
    -> run handler -> return result in a0 for returning calls
```

Count at dispatch so every registered call follows the same rule, including
calls such as `exit` that never return. Use `myproc()` to select the owner.
Timer interrupts, page faults and internal kernel function calls bypass this
accounting path.

| Event | Policy and reason |
| --- | --- |
| Valid request | Count once before the handler, even if it fails. A failed request still uses kernel services. |
| Unknown number or missing handler | Preserve xv6 error handling. Never index a counter before validation. |
| Process allocation or reuse | Zero all counters in `allocproc()` so old activity cannot leak into a new process. |
| Fork | Count the attempt in the parent. A new child starts at zero because it issued none of the parent's calls. |
| Exec | Keep counters. The program image changes while the process identity remains. |
| Exit | Count entry and discard the statistics when the slot is reclaimed. |
| Statistics query | Count the query itself, including failed queries. Never reset the counters. |
| Overflow | Use unsigned 64-bit wraparound and unsigned subtraction for differences. |

### Snapshot interface

```c
struct syscall_stats {
  uint64 counts[NSYSCALLS];
};

int sysstat(struct syscall_stats *out);
```

Store one shared-layout structure in the private fields of each process.
Index by syscall number, leaving slot zero unused. Cover the highest assigned
number plus one, including holes. Check capacity against the dispatch table at
compile time. Avoid relying on `SYS_sysstat` being last.

The handler checks the destination range against the process size and
uses `copyout()` to enforce page permissions. A copy can fail partway,
so callers discard the buffer on failure. Stock xv6 runs a process on
only one CPU at a time. The caller owns its counters and needs no extra lock.

### Integration map

| Location | Responsibility |
| --- | --- |
| `kernel/syscall.h`, `kernel/sysstat.h` | Assign the syscall ID, define capacity and share the snapshot layout. |
| `kernel/proc.h`, `kernel/proc.c` | Store and initialize process-private counters. |
| `kernel/syscall.c`, `kernel/sysproc.c` | Register the handler, count dispatches and copy snapshots. |
| `user/user.h`, `user/usys.pl` | Declare the interface and generate the syscall stub. |
| `user/sysstat.c`, `user/sysstattest.c` | Run the demo and independently test the accounting rules. |
| `Makefile` | Include both executables in `UPROGS`. |

The standalone assignment is `SYS_sysstat = 23` with 24 slots.
Keep the structure separate from `kernel/syscall.h` because the generated
assembly includes that header. If the class combines modules, coordinate
IDs and update `NSYSCALLS` to cover the highest registered number plus one.
Check dispatcher edits alongside tracing and process fields alongside
scheduler changes. Rerun the tests on the combined tree.

## Verified milestones

- [x] Import the pinned MIT tree and verify the baseline build and boot.
- [x] Trace `getpid` through the user stub, trap handler and dispatcher.
- [x] Implement per-process counters and the caller snapshot API.
- [x] Verify the workload from zero through 10000 iterations and reject invalid inputs.
- [x] Check T01–T09, all 75 upstream cases and three recovery cases on one and three CPUs.
- [x] Compare 42 runs with the predictions and measure the 12 KiB process table increase.
- [x] Prepare the five-page report and verify the source ZIP from fresh extractions.

The [experiment record](experiments/README.md) contains the reproduction
steps, raw logs, measured revision, counts and storage comparison.
The [report](CS333_Gp-C1_M17.pdf) summarizes the tests and contributions.

## Regression checks

Linux CI builds xv6 and runs the module, upstream and recovery checks
using `test-xv6.py`. The harness waits for the xv6 shell prompt before
sending commands so slow boots do not drop input. The module check requires
zero failures from `sysstattest` and a passing `sysstat 5` with a total of 16.
The macOS job checks the build.

The initial ZIP verification ran five remaining single-CPU upstream cases
individually after an interruption. The subsequent audit of `c18683b`
completed all 75 cases uninterrupted on each CPU setting.

## Remaining work

- [ ] Confirm the instructor's baseline and class-wide syscall allocation.
- [ ] Both teammates independently review the report, reproduce the build
      and rehearse the [demo and individual viva](DEMO_GUIDE.md).
- [ ] Present on 28 December 2026, 2–5 pm, then submit the separate PDF
      and ZIP by the deadline announced on LMS.
