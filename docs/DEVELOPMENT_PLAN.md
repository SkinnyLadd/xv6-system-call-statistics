# System call statistics development plan

CS-333 Operating Systems | Fall 2026 | BSCS-14C | Gp-C1 | Module 17

**Team baseline.** Use MIT xv6-RISC-V at
[`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f).
We chose the tip of `riscv` on 17 December to align with fresh class checkouts.
Keep the SHA fixed so we can compare the same tests before and after Module 17.
The handout does not name a commit. Instructor approval and the class-wide
syscall allocation are still unconfirmed.

## Linux baseline, 17 December 2026

Codex imported `fa2ddcb` at the repository root on `chore/import-xv6`.
All 81 imported files match upstream contents and executable permissions.
The only overlapping path was `.gitignore`, which now includes both sets of
rules. MIT's `README` remains an input to `mkfs`. The project instructions
are in [README.md](../README.md#build-and-run-on-linux).

Codex ran `make clean` and `make qemu` from the project root with the default
three CPUs. The results below matched the initial run on a temporary MIT
export. Both builds emitted linker warnings about RWX load segments in
`kernel/kernel` and `user/_forktest`.

| Check | Expected | Observed |
| --- | --- | --- |
| Boot | Reach the xv6 shell | `init: starting sh` and a prompt |
| `ls` | List the filesystem | Listed `README`, `sh`, `usertests` and other files |
| `echo hello` | Print `hello` | Printed `hello` |
| `usertests` | All quick and slow tests pass | 69 quick and 6 slow tests passed, ending with `ALL TESTS PASSED` |

A second clean build with `make qemu CPUS=1` reproduced the boot, `ls` and
`echo hello` results. The full single-CPU suite is scheduled for milestone 5.

Both members still need to reproduce the baseline. Use the pinned source
for comparisons because the Assignment 1 checkout (`f780d78`) has a
different `usertests` suite.

## CI test harness

The upstream crash test sometimes timed out while waiting for the `dorphan`
program to report that it was ready. Codex reproduced the same timeout by
delaying QEMU startup. The harness now waits up to 30 seconds for the xv6
shell prompt before sending input and includes recent console output on
failure. All three crash-recovery checks passed with a two-second startup
delay on each QEMU launch.

## Phase 2 snapshot API, 17 December 2026

The standalone build uses provisional ID 23 for `SYS_sysstat`. Confirm the
class allocation before integrating other modules. `kernel/sysstat.h` defines
24 counter slots, including zero. A compile-time assertion checks the size
against the dispatch table. On the RISC-V builds, `riscv64-unknown-elf-nm -S
kernel/kernel` showed that the `proc` array grew from 0x5a00 to 0x8a00
bytes. That is 12 KiB across 64 slots, or 192 bytes per slot.

Codex ran `sysstattest` after clean boots with `make qemu` and
`make qemu CPUS=1`. Both runs reported zero failures. Each test checked all
slots. The table lists the nonzero counts, using differences except for T04.

| Test | Expected | Observed with 1 and 3 CPUs |
| --- | --- | --- |
| T01 | Only the second query adds a call | 1 sysstat |
| T02 | Count the controlled calls and the final query | 10 getpid, 4 uptime, 1 sysstat |
| T03 | Count three failed attempts | 3 close, 1 sysstat, all closes returned -1 |
| T04 | The child sees only its own first query | 1 sysstat |
| T06 | Reject both invalid destinations and recover | Both returned -1, the next query succeeded, 3 sysstat |

The full `usertests` suite passed all 75 cases in both CPU configurations.
With three CPUs, `./test-xv6.py crash` also passed all three recovery checks.

## Goal and scope

Measure how often each process invokes each system call. Demonstrate the result
with a repeatable workload, explain failed calls and process isolation, and
preserve existing xv6 behavior.

The [project handout](../references/CS333_Project_Handout.docx) requires an
independent implementation and a standalone submission. The interface, policies
and tests below are our design choices. Follow the [team conventions](../CONVENTIONS.md).

Keep the kernel change small. Leave arbitrary PID queries, command wrapping,
timing, filtering, resets, persistent logs and scheduler changes outside this
module. The shell launches separate processes, so running `sysstat` after `ls`
would measure a different process. Run the workload inside `sysstat` itself.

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

In `sys_sysstat()`, obtain the user address with `argaddr()`, reject null,
and copy only the caller's statistics using the approved revision's `copyout()`.
Return 0 on success and -1 on failure. Discard the output on failure. Never
directly dereference a user pointer in the kernel.

The current process is the only reader and writer during normal execution.
Verify the single-threaded process model on the approved revision. Under that
model no extra global lock is needed.

### Integration map

Confirm these paths against the approved [MIT source](https://github.com/mit-pdos/xv6-riscv).

| Location | Responsibility |
| --- | --- |
| `kernel/syscall.h`, `kernel/sysstat.h` | Assign the syscall ID, define capacity and share the snapshot layout. |
| `kernel/proc.h`, `kernel/proc.c` | Store and initialize process-private counters. |
| `kernel/syscall.c`, `kernel/sysproc.c` | Register the handler, count dispatches and copy snapshots. |
| `user/user.h`, `user/usys.pl` | Declare the interface and generate the syscall stub. |
| `user/sysstat.c`, `user/sysstattest.c` | Run the demo and independently test the accounting rules. |
| `Makefile` | Include both executables in `UPROGS`. |

**Findings from `fa2ddcb`.** Recheck these details if the course revision differs.

- The generated `getpid` stub loads 11 into `a7` and executes `ecall`.
  `uservec` saves the registers. `usertrap()` advances the saved PC and calls
  `syscall()`. Increment inside its existing valid-handler branch, just before
  `syscalls[num]()`. `sys_getpid()` returns `myproc()->pid` through saved `a0`,
  which `userret` restores.
- `kfork()` calls `allocproc()` and copies the trapframe and user memory.
  Zeroing the private counters in `allocproc()` covers both fork and slot
  reuse. `kexec()` replaces the user image while keeping the process structure.
- `SYS_sync` is 22, the highest ID here. If 23 is available for `sysstat`,
  24 slots including zero cost 192 bytes per process, or 12 KiB across
  `NPROC = 64` before padding. Check the final table size at compile time.
- `argaddr()` returns void. After rejecting null, use the five-argument
  `copyout(p->pagetable, p->sz, dst, src, len)` on this revision. Keep the
  C structure out of `kernel/syscall.h` because generated assembly includes it.

**Class collaboration.** Trace shares the dispatcher. Sysinfo and waitpid
also register calls. CPU accounting and schedulers touch process state.
User commands share the build list. Keep edits local, use module-specific
names and preserve existing signatures and numbers. If the class combines
modules, coordinate new IDs and shared definitions, review overlapping edits
and rerun tests on the combined tree. Keep our submission independent.

## Development milestones

Complete changes end to end. Check off work only after verification. Record
the reason for design changes and keep actual results with the tested revision.

### 1. Reproduce the baseline

- [x] Select the team SHA and verify a clean build and boot on Linux.
- [x] Import the team baseline at the repository root, retain the MIT license and existing project files, and verify source integrity.
- [x] Record the SHA, Linux distribution, RISC-V compiler, Make and QEMU versions in the README.
- [x] Run the full baseline on the imported tree with the default three CPUs.
- [ ] Confirm the instructor-approved revision against the team baseline.
- [ ] Both members run `make clean`, then `make qemu`. Run `ls`, `echo hello` and `usertests` in xv6. Record the baseline and resolve setup failures.

### 2. Trace the existing code

- [x] Follow `getpid()` from its stub through dispatch and back. Identify the trapframe registers, process owner and validation branch.
- [x] Inspect allocation, fork, exec and reclamation. Check existing syscall numbers and the user-memory copy interface.
- [ ] Check for a class allocation for `SYS_sysstat`. If none exists, use 23 provisionally in the standalone build. Confirm the ID and recalculate capacity before combining modules.
- [ ] Both members explain where counting belongs and why the child starts fresh.

### 3. Deliver a working snapshot API

- [x] Implement the shared structure, initialization, dispatcher update, registration, handler and user stub together.
- [x] Build a focused test that queries before and after known calls, then tries an invalid destination. Confirm exact counts and successful recovery.
- [x] Document the interface and verify a clean boot before adding the full command.

### 4. Deliver the controlled workload

- [x] Implement the command contract below, including argument validation, comparison, formatting and exit status.
- [x] Register it in the build and check default, zero, maximum and invalid inputs. Document usage and verified output.

Codex checked the printed counts against the predictions below on one and
three CPUs. The default, 0, 1, 0005, 10, 100, 1000 and 10000 all passed.
Observed totals were 16, 1, 4, 16, 31, 301, 3001 and 30001 respectively.
Both configurations rejected `-1`, `+5`, `5abc`, `10001`, 80 nines and
`5 10` with usage output. All five `sysstattest` cases still passed.

A temporary xv6 parent verified status 0 at both limits and status 1 for
invalid arguments, including an empty string passed via `exec`. A temporary
host test simulated each snapshot failing and an unexpected write. All
three returned status 1. The three-CPU build also passed all 75 upstream
tests and all three crash-recovery checks. The repeated workload experiment
is recorded separately in milestone 6.

### 5. Verify correctness and regressions

- [x] Complete T01 through T09 in `sysstattest`. Register it in the build and report each verdict and a failure summary.
- [x] Run both programs and baseline checks under default `make qemu` and `make qemu CPUS=1`. Investigate differences and resolve regressions.
- [x] Record commands, CPU configuration, expected and observed results, verdicts and explanations.

### 6. Analyse measurements

- [x] Repeat the workload sweep three times per CPU configuration, compare predictions with observations and graph counts against iterations.
- [x] Explain failed attempts, isolation, query overhead, memory cost and limitations.

All 42 workload invocations matched the predictions. Both successful and
failed calls were counted, and the measured process table grew by 12 KiB.
See the [experiment results and evidence](experiments/README.md).

### 7. Prepare the submission

- [x] Finish the README, report, references and team-reported contribution record.
- [x] Build the source ZIP and verify it from fresh extractions.
- [ ] Both teammates independently review the report, reproduce the build and rehearse the live demonstration and individual viva.
- [ ] Submit the verified PDF and ZIP after the presentation by the deadline announced on LMS.

#### Submission plan

1. **Record the release baseline.** Start from the merged project revision
   that contains the experiment evidence. Record the upstream SHA and
   project SHA separately. Confirm the course revision and whether another
   group uses syscall ID 23. If either is still pending, state the current
   status in the README and report. Both teammates should reproduce the
   clean build and record their results and actual contributions.
2. **Write and review the report.** Produce `CS333_Gp-C1_M17.pdf` in
   3–5 pages excluding appendices. Include the section, group, module, both
   names and CMS IDs, plus references and the course-required AI-use declaration.
   Use this outline.

   | Section | Evidence to include |
   | --- | --- |
   | Problem and design | Explain per-process accounting, the dispatch and snapshot paths, and the rules for failed calls, fork, exec and slot reuse. Identify the changed files and key functions. |
   | Implementation and validation | Show a short `sysstat` example and summarize T01–T09 and the upstream regressions. State the CPU configurations and exact revisions tested. |
   | Experiments and analysis | Include the expected-versus-observed table and the workload plot. Report 42 workload invocations, the failed-call comparison and the 12 KiB storage increase. Discuss the syscall query offset and the limits of the measurements. |
   | Contributions and references | Record each teammate's implementation, testing, analysis and documentation work. Cite MIT xv6, the course handout and any assistance used. |

3. **Finalize the README.** Check that a teammate can use it from a fresh
   extraction to install prerequisites, run `make clean && make qemu`,
   exit QEMU, and invoke `sysstat`, `sysstattest`, and `usertests`.
   Include `make qemu CPUS=1` and the expected demo outputs.
4. **Build and test the ZIP.** Run `make clean` in a release copy and
   create `CS333_Gp-C1_M17.zip` containing the modified xv6 source, test
   programs, README and license. Keep build outputs, `.git`, and local
   settings out of the ZIP. Extract it into an empty directory and use
   the README to build and boot it. Verify `sysstat 5` gives 16 total
   calls, `sysstat 0` gives 1, and `sysstat 1000` gives 3001.
   Check that `sysstattest` reports zero failures and rerun the upstream
   tests with one and three CPUs. Record the archive-tested revision and
   results, and open the PDF to check that the figure and tables render.
5. **Rehearse and submit.** Both teammates should run the demo and practice
   explaining dispatch, process isolation, safe user-memory copying,
   limitations and their own contributions. The CS14C demo and individual
   viva are on 28 December from 2–5 pm. Submit the verified PDF and ZIP
   after the presentation by the deadline announced on LMS.

## Controlled workload

Run `sysstat [iterations]`. Default to 5. Accept one optional decimal integer
from 0 through 10000. Check the limit while parsing to prevent overflow.
Reject empty arguments, signs, non-digits, excessive values and extra arguments
with a usage message. Test `-1`, `5abc`, `10001`, a very long number and `5 10`.

1. Parse arguments and take a baseline snapshot.
2. Repeat two `getpid()` calls and one `uptime()` call per iteration.
3. Take the final snapshot before printing. Printing can issue `write()` calls.
4. Subtract the baseline from the final snapshot for every slot. Verify that all unlisted differences are zero.
5. Display expected and actual counts, unexpected changes and a verdict. Return zero only on a verified match. Report query failures and exit nonzero.

| Iterations | getpid | uptime | sysstat | Total increase |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 0 | 0 | 1 | 1 |
| 1 | 2 | 1 | 1 | 4 |
| 5 | 10 | 5 | 1 | 16 |
| 10 | 20 | 10 | 1 | 31 |
| 100 | 200 | 100 | 1 | 301 |
| 1000 | 2000 | 1000 | 1 | 3001 |
| 10000 | 20000 | 10000 | 1 | 30001 |

For N iterations the workload issues 3N calls. The first query is already
included in the baseline. Only the final query adds to the difference, giving
3N + 1. Subtraction also removes startup activity such as the shell child's exec.

## Correctness tests

Use independent assertions in `sysstattest`. Return nonzero if any test fails.
Keep diagnostics outside measured intervals. Check fork and wait results,
reap each child and use its exit status to communicate its verdict.

| ID | Procedure | Expected result |
| --- | --- | --- |
| T01 | Take two snapshots with no workload. | Only sysstat increases by 1. |
| T02 | Call getpid 10 times and uptime 4 times between queries. | Increases of 10, 4 and 1 for getpid, uptime and sysstat respectively. |
| T03 | Call close(-1) three times between queries. | All return -1. Close increases by 3 and sysstat by 1. |
| T04 | Call getpid 10 times, fork and query immediately in the child. | Child's absolute counts are zero except sysstat at 1. |
| T05 | Snapshot before fork. Parent calls getpid 3 times and waits. Child calls getpid 100 times and checks its own snapshot. | Parent increases by 3 getpid, 1 fork, 1 wait and 1 query. Child sees 100 getpid and 1 query. |
| T06 | Between valid queries pass null and an out-of-range destination to sysstat. | Both return -1. Final query succeeds and sysstat increases by 3. |
| T07 | Capture four consecutive snapshots. | Each adjacent pair differs by 1 for sysstat alone. |
| T08 | In a fresh child call getpid 5 times, then exec the test binary in verification mode. Query immediately. | The new image sees 5 getpid calls and 1 exec. Fail if exec returns. |
| T09 | Fork and reap sequentially more times than the process table has slots. Each child checks initial counts, issues getpid and exits. | Each first snapshot has only sysstat at 1, even after slot reuse. |

### Phase 4 verification, 18 December 2026

Codex ran `sysstattest` in clean builds with `make qemu` (three CPUs)
and `make qemu CPUS=1`. All nine tests passed in both runs, each ending
with `sysstattest: 0 failures`. The checks verified that unlisted counters
were unchanged in snapshots compared by difference and zero in absolute
snapshots.

| Test | Observed with one and three CPUs |
| --- | --- |
| T01 | The second query added exactly 1 sysstat call. |
| T02 | The interval added 10 getpid, 4 uptime and 1 sysstat. |
| T03 | All three closes returned -1. The interval added 3 close and 1 sysstat. |
| T04 | The child's first snapshot contained only 1 sysstat. |
| T05 | The parent added 3 getpid, 1 fork, 1 wait and 1 sysstat. The child recorded 100 getpid and 1 sysstat. |
| T06 | Both invalid queries returned -1. The next valid snapshot showed an increase of 3 sysstat. |
| T07 | Each of the three adjacent snapshot pairs differed only by 1 sysstat. |
| T08 | The re-executed child recorded 5 getpid, 1 exec and 1 sysstat. |
| T09 | All 65 children recorded only 1 sysstat in their first snapshot. |

| Check | Expected | Observed with one and three CPUs |
| --- | --- | --- |
| Boot, `ls` and `echo hello` | Reach the shell, list the programs and print `hello` | All matched. |
| `sysstat` and the iteration sweep above | Each row matches the workload predictions | All matched, including a total of 1 at zero iterations and 30001 at 10000. |
| `sysstat` with `-1`, `5abc`, `10001`, 80 nines or `5 10` | Print usage for each invalid input | All five printed usage. |
| xv6 `usertests` | All 75 upstream cases pass | 71 passed before a session restart. The remaining four passed individually on fresh images. |
| `CPUS=1 ./test-xv6.py crash` and `CPUS=3 ./test-xv6.py crash` | Recover the log, orphaned file and orphaned directory | All three checks passed in each run. |

The four upstream cases rerun individually were `badwrite`, `execout`,
`diskfull` and `outofinodes`.

In temporary one-CPU builds, Codex verified that T05, T07, T08 and T09
failed when counters leaked to the parent, reset after a query, reset on
exec or skipped initialization on slot reuse, respectively.

## Analysis and evidence

### Collect the workload measurements

1. Start from a clean checkout of the tested project commit. Record its SHA,
   the run date, the host OS and architecture, and the compiler, Make and QEMU
   versions. Build once with `make clean` followed by
   `make kernel/kernel fs.img`. Use the same build for both CPU configurations.
2. Start QEMU with `make qemu CPUS=1` or `make qemu CPUS=3`. Capture the
   full console output in one log per boot, for example
   `script -q -c 'make qemu CPUS=1' cpu1-run1.log` from the host shell.
   Wait for the xv6 prompt, run `sysstattest` and verify zero failures.
3. At the xv6 prompt, run the following commands in order. Each command
   launches a fresh process. Wait for its verdict and the next prompt before
   starting the next command.

   ```sh
   sysstat 0
   sysstat 1
   sysstat 5
   sysstat 10
   sysstat 100
   sysstat 1000
   sysstat 10000
   ```

4. Quit QEMU and repeat the sweep twice more at each CPU setting. This gives
   three sweeps on one CPU and three on three CPUs, for 42 workload
   invocations. Keep the order and workload fixed across the six boots.
5. Transcribe the four printed counts for each invocation into a CSV. Use
   one row per counter or total with columns `cpus`, `run`, `iterations`,
   `counter`, `expected`, `observed` and `verdict`. Keep the raw logs
   and calculate expected values independently from the workload formulas.

All 42 invocations should print `PASS`. For N iterations the expected counts
are 2N for getpid, N for uptime, 1 for sysstat and 3N + 1 in total. All other
counter deltas should be zero. The endpoints should produce totals of 1 and
30001. Expect exact agreement across all repeats and both CPU settings.
Preserve any failing log and rerun the affected case with the same build and
CPU setting before checking dispatch, iteration counts and snapshot boundaries.

### Explain what the measurements show

- **Scaling and query cost.** Plot the expected count lines and the observed
  points against iterations. Use a linear axis to show the slopes and a
  small table for the zero and one iteration cases, where the query offset
  is easiest to see. Summarize the maximum absolute difference for each row
  across all six sweeps. Explain why the first query is part of the baseline,
  why the second adds one, and how taking both snapshots before printing
  keeps output writes out of the interval.
- **Failed calls.** In a small experiment program, bracket three successful
  `getpid()` calls with snapshots. In a separate interval do the same for
  three `close(-1)` calls. Save the return values and print after both
  intervals. Expect the target counter to increase by three and sysstat by
  one in each interval, with positive PIDs and three `-1` close returns.
  Use T03 as supporting evidence for counting attempts before handlers run.
- **Isolation.** Use T04, T05 and T09 from the recorded `sysstattest` run
  to explain fresh child counters, separate parent and child activity, and
  initialization on slot reuse. Use T08 to show what stays with a process
  across exec.
- **Storage and work.** Use `riscv64-unknown-elf-nm -S kernel/kernel` to
  compare the size of the `proc` symbol in the pinned upstream baseline and
  tested build with the same toolchain. With 24 64-bit counters and 64
  process slots, expect an increase of 192 bytes per slot and 12 KiB
  overall. A dispatch increment is O(1). Initialization and retrieval are
  O(S) for S counter slots. The complete workload command is O(N + S).

The report evidence should include the environment and commit, raw logs and
CSV, the plot, a compact expected-versus-observed table, and a short
interpretation of the failure and isolation checks. Counts measure attempts.
The interface returns only the caller's counters, and reclaimed processes
have no history. The experiment collects counts and storage sizes, so draw
no conclusions about elapsed time or syscall latency.

## Team and schedule

Proposed responsibilities are for planning. Record actual contributions in the report.

| Area | Ahsan Adil | Muhammad Hamza Malik |
| --- | --- | --- |
| Environment and process accounting | Lead | Verify and review |
| Snapshot handler and command | Review | Lead |
| Process lifecycle tests | Lead | Review |
| Failure and input tests | Review | Lead |
| Interface, experiments, report and demonstration | Joint | Joint |

Both members review the full implementation. Use focused branches and PRs
under the [team conventions](../CONVENTIONS.md).

| December 2026 | Target |
| --- | --- |
| 17 | Pin and import the revision, test the Linux baseline and trace the source |
| 18 | Confirm the course revision, reproduce the baseline on both machines and implement kernel accounting and retrieval |
| 19 | Controlled workload |
| 20-21 | Correctness and regression tests |
| 22-23 | Measurements and analysis |
| 24-25 | README, report and evidence |
| 26-27 | Clean rebuild and rehearsal |
| Monday 28, 2-5 pm | CS14C demonstration and individual viva |

## Demonstration and submission

Predict each result before running these commands inside xv6.

```sh
sysstat 5
sysstat 0
sysstat 1000
sysstattest
```

Show counter storage, initialization, dispatch and safe retrieval. Both members
should explain privilege transitions, a7 and a0, process ownership, fork and
exec, user memory, locking assumptions, overhead and test results. Be ready
to explain personal contributions and how assisted work was verified.

Submit after the presentation by the deadline announced on LMS.

- [x] Identify the section, group, module, names and CMS IDs in both README and report.
- [x] Include the upstream and measured project commits, environment and reproducible build, run and test commands in the README. Note the pending course confirmation.
- [x] Prepare the five-page `CS333_Gp-C1_M17.pdf` with the design, implementation, measured results, plot, limitations and references.
- [x] Include the team-reported equal split in the contribution table and the course-required AI-use declaration.
- [x] Run `make clean` before creating `CS333_Gp-C1_M17.zip` with the modified xv6 source tree, test programs and README.
- [x] Extract the ZIP into fresh directories. Follow the README to build, boot and rerun the demonstration and regression checks.

### Submission package verification, 18 December 2026

The ZIP uses the source tree from `ad604c6` with the release README and
demo guide. The archive passed `unzip -t`, and the extracted files matched
the release copy. The ZIP SHA-256 is
`c9242167db60b9ae2abdfcec4a8f401d13c956aeb796835528f8c0521bdf0dcf`.

Both extractions built, displayed the expected workload totals, rejected
the tested invalid inputs, passed all nine `sysstattest` cases and passed
all three crash-recovery checks. With three CPUs all 75 upstream cases
passed in one run. The one-CPU run was interrupted after 70 passes. The
five remaining cases passed individually on fresh filesystem images.

The [final PDF report](CS333_Gp-C1_M17.pdf) was checked visually for page
layout, table rendering and plot legibility. The source ZIP is a separate
submission file.
