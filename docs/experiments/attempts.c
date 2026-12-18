#include "kernel/types.h"
#include "kernel/syscall.h"
#include "kernel/sysstat.h"
#include "user/user.h"

static int
check_interval(const char *name, int syscall, int returns[3],
               const struct syscall_stats *before,
               const struct syscall_stats *after)
{
  int failed = 0;

  for (int i = 0; i < NSYSCALLS; i++) {
    uint64 expected = i == syscall ? 3 : i == SYS_sysstat ? 1 : 0;
    uint64 observed = after->counts[i] - before->counts[i];
    if (observed != expected) {
      fprintf(2, "%s counter %d expected %lu, got %lu\n", name, i, expected,
              observed);
      failed = 1;
    }
  }
  for (int i = 0; i < 3; i++) {
    if (syscall == SYS_getpid ? returns[i] <= 0 : returns[i] != -1)
      failed = 1;
  }
  printf("%s returns %d %d %d delta %lu sysstat %lu\n", name, returns[0],
         returns[1], returns[2], after->counts[syscall] - before->counts[syscall],
         after->counts[SYS_sysstat] - before->counts[SYS_sysstat]);
  return failed;
}

int
main(void)
{
  struct syscall_stats pid_before, pid_after, close_before, close_after;
  int pids[3], closes[3];

  if (sysstat(&pid_before) < 0)
    goto snapshot_error;
  for (int i = 0; i < 3; i++)
    pids[i] = getpid();
  if (sysstat(&pid_after) < 0 || sysstat(&close_before) < 0)
    goto snapshot_error;
  for (int i = 0; i < 3; i++)
    closes[i] = close(-1);
  if (sysstat(&close_after) < 0)
    goto snapshot_error;

  int failed = check_interval("getpid", SYS_getpid, pids, &pid_before, &pid_after);
  failed |= check_interval("close", SYS_close, closes, &close_before, &close_after);
  printf("%s\n", failed ? "FAIL" : "PASS");
  return failed;

snapshot_error:
  fprintf(2, "attempts: snapshot failed\n");
  return 1;
}
