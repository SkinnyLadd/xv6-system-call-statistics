#include "kernel/types.h"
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
  struct syscall_stats zero = {0}, child;
  uint64 expected[NSYSCALLS] = {[SYS_sysstat] = 1};
  int status;

  for (int i = 0; i < 10; i++)
    getpid();
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0)
    exit(sysstat(&child) < 0 || check(&zero, &child, expected) < 0);
  if (wait(&status) != pid || status != 0)
    return -1;
  return 0;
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
run(char *name, int (*test)(void))
{
  int failed = test() != 0;
  printf("%s: %s\n", name, failed ? "FAIL" : "PASS");
  return failed;
}

int
main(void)
{
  int failures = 0;
  failures += run("T01 empty interval", empty);
  failures += run("T02 known calls", known);
  failures += run("T03 failed calls", failed);
  failures += run("T04 fresh child", freshchild);
  failures += run("T06 invalid destinations", invalid);
  printf("sysstattest: %d failures\n", failures);
  return failures != 0;
}
