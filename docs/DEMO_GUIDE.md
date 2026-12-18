# Module 17 demo and viva guide

BSCS-14C · Gp-C1 · Demo and individual viva on 28 December 2026, 2–5 pm

## Live demo

In the extracted source tree, run `make clean` and then `make qemu`.
At the xv6 prompt, predict the counts before running each command.

| Command | Expected output |
| --- | --- |
| `sysstat 0` | 0 getpid, 0 uptime, 1 sysstat, total 1, PASS |
| `sysstat 5` | 10 getpid, 5 uptime, 1 sysstat, total 16, PASS |
| `sysstat 1000` | 2000 getpid, 1000 uptime, 1 sysstat, total 3001, PASS |
| `sysstat 10001` | Usage message and exit status 1 |
| `sysstattest` | T01–T09 pass, followed by `sysstattest: 0 failures` |

Show the dispatcher in `kernel/syscall.c`, initialization in
`kernel/proc.c` and snapshot retrieval in `kernel/sysproc.c`. Use the
[workload plot](experiments/syscall-counts.pdf) to explain the two slopes
and the extra query. The full upstream test suite takes several minutes,
so run it before rehearsal.

## Questions both teammates should practise

| Question | Points to cover |
| --- | --- |
| How does a user program enter the kernel? | The stub loads the syscall number into `a7` and executes `ecall`. The trap handler advances the saved program counter and invokes the dispatcher. A returning syscall places its result in `a0`. |
| Why does a failed call count? | A registered request increments its counter before the handler runs. `close(-1)` reaches its handler and returns -1. Unknown numbers follow the existing error path without accounting. |
| What happens across fork, exec and exit? | The parent records fork. The child starts with zeroed counters. Exec keeps the owning process slot and its counters. Exit counts on entry, and slot reuse clears prior activity. |
| How does the snapshot reach user memory? | The handler checks the destination range and uses `copyout()` with the caller's page table. User code discards the destination on failure. |
| Why doesn't the design need a new lock? | Each stock xv6 process has one executing context at a time and reads or updates its own counters. Allocation clears them before the slot can run. |
| Why does zero iterations still count one call? | The initial query is part of the baseline. The final query counts before it copies the final snapshot. Printing happens after that snapshot. |
| What does the experiment establish? | All 42 runs matched the count predictions. The process table grew by 12 KiB. Counts measure syscall attempts and the experiment doesn't measure elapsed time. |

Each teammate should also explain the parts they worked on and name the
tests they personally ran or reviewed.
