#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/syscall.h"
#include "kernel/sysstat.h"
#include "user/user.h"

static int
check(struct syscall_stats *before, struct syscall_stats *after, uint64 *want)
{
  for (int i = 0; i < NSYSCALLS; i++) {
    uint64 delta = after->counts[i] - before->counts[i];
    if (delta != want[i]) {
      fprintf(2, "syscall %d: expected %lu, got %lu\n", i, want[i], delta);
      return -1;
    }
  }
  return 0;
}

static int
check_first(uint64 *want)
{
  struct syscall_stats zero = {0}, snapshot;

  if (sysstat(&snapshot) < 0)
    return -1;
  return check(&zero, &snapshot, want);
}

static int
reap(int pid)
{
  int status;

  if (wait(&status) != pid || status != 0)
    return -1;
  return 0;
}

static int
empty(void)
{
  struct syscall_stats before, after;
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 1};

  if (sysstat(&before) < 0 || sysstat(&after) < 0)
    return -1;
  return check(&before, &after, expected);
}

static int
known(void)
{
  struct syscall_stats before, after;
  uint64 expected[NSYSCALLS] = {
    [SYS_getpid] = 10,
    [SYS_uptime] = 4,
    [SYS_sysstat] = 1,
  };

  if (sysstat(&before) < 0)
    return -1;
  for (int i = 0; i < 10; i++)
    getpid();
  for (int i = 0; i < 4; i++)
    uptime();
  if (sysstat(&after) < 0)
    return -1;
  return check(&before, &after, expected);
}

static int
failed(void)
{
  struct syscall_stats before, after;
  uint64 expected[NSYSCALLS] = {[SYS_close] = 3, [SYS_sysstat] = 1};

  if (sysstat(&before) < 0)
    return -1;
  for (int i = 0; i < 3; i++)
    if (close(-1) != -1)
      return -1;
  if (sysstat(&after) < 0)
    return -1;
  return check(&before, &after, expected);
}

static int
freshchild(void)
{
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 1};

  for (int i = 0; i < 10; i++)
    getpid();
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0)
    exit(check_first(expected) < 0);
  return reap(pid);
}

static int
isolation(void)
{
  struct syscall_stats before, after;
  uint64 parent[NSYSCALLS] = {
    [SYS_fork] = 1,
    [SYS_wait] = 1,
    [SYS_getpid] = 3,
    [SYS_sysstat] = 1,
  };
  uint64 child[NSYSCALLS] = {[SYS_getpid] = 100, [SYS_sysstat] = 1};

  if (sysstat(&before) < 0)
    return -1;
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    for (int i = 0; i < 100; i++)
      getpid();
    exit(check_first(child) < 0);
  }
  for (int i = 0; i < 3; i++)
    getpid();
  if (reap(pid) < 0 || sysstat(&after) < 0)
    return -1;
  return check(&before, &after, parent);
}

static int
invalid(void)
{
  struct syscall_stats before, after;
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 3};

  if (sysstat(&before) < 0 || sysstat(0) != -1 ||
      sysstat((struct syscall_stats *)-1) != -1 || sysstat(&after) < 0)
    return -1;
  return check(&before, &after, expected);
}

static int
repeated(void)
{
  struct syscall_stats snapshots[4];
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 1};

  for (int i = 0; i < 4; i++)
    if (sysstat(&snapshots[i]) < 0)
      return -1;
  for (int i = 1; i < 4; i++)
    if (check(&snapshots[i - 1], &snapshots[i], expected) < 0)
      return -1;
  return 0;
}

static int
acrossexec(void)
{
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    char *args[] = {"sysstattest", "--check-exec", 0};

    for (int i = 0; i < 5; i++)
      getpid();
    exec("/sysstattest", args);
    fprintf(2, "sysstattest: exec failed\n");
    exit(1);
  }
  return reap(pid);
}

static int
reuse(void)
{
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 1};

  for (int i = 0; i < NPROC + 1; i++) {
    int pid = fork();
    if (pid < 0)
      return -1;
    if (pid == 0) {
      if (check_first(expected) < 0)
        exit(1);
      // Leave recorded activity in the slot before the parent reaps us.
      getpid();
      exit(0);
    }
    if (reap(pid) < 0)
      return -1;
  }
  return 0;
}

static int
run(char *name, int (*test)(void))
{
  int failed = test() != 0;
  printf("%s: %s\n", name, failed ? "FAIL" : "PASS");
  return failed;
}

int
main(int argc, char **argv)
{
  int failures = 0;

  if (argc == 2 && strcmp(argv[1], "--check-exec") == 0) {
    uint64 expected[NSYSCALLS] = {
      [SYS_exec] = 1,
      [SYS_getpid] = 5,
      [SYS_sysstat] = 1,
    };
    return check_first(expected) < 0;
  }
  if (argc != 1) {
    fprintf(2, "usage: sysstattest\n");
    return 1;
  }

  failures += run("T01 empty interval", empty);
  failures += run("T02 known calls", known);
  failures += run("T03 failed calls", failed);
  failures += run("T04 fresh child", freshchild);
  failures += run("T05 parent and child isolation", isolation);
  failures += run("T06 invalid destinations", invalid);
  failures += run("T07 repeated snapshots", repeated);
  failures += run("T08 counters across exec", acrossexec);
  failures += run("T09 process slot reuse", reuse);
  printf("sysstattest: %d failures\n", failures);
  return failures != 0;
}
