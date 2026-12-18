#include "kernel/types.h"
#include "kernel/syscall.h"
#include "kernel/sysstat.h"
#include "user/user.h"

#define MAX_ITERATIONS 10000

static int
parse_iterations(char *s)
{
  int n = 0;

  if (*s == 0)
    return -1;
  for (; *s; s++) {
    if (*s < '0' || *s > '9')
      return -1;
    int digit = *s - '0';
    if (n > (MAX_ITERATIONS - digit) / 10)
      return -1;
    n = n * 10 + digit;
  }
  return n;
}

int
main(int argc, char **argv)
{
  int n = argc == 2 ? parse_iterations(argv[1]) : 5;
  struct syscall_stats before, after;

  if (argc > 2 || n < 0) {
    fprintf(2, "usage: sysstat [iterations] (0-%d)\n", MAX_ITERATIONS);
    return 1;
  }

  // Keep output outside the interval so write calls do not affect the counts.
  if (sysstat(&before) < 0) {
    fprintf(2, "sysstat: initial snapshot failed\n");
    return 1;
  }
  for (int i = 0; i < n; i++) {
    getpid();
    getpid();
    uptime();
  }
  if (sysstat(&after) < 0) {
    fprintf(2, "sysstat: final snapshot failed\n");
    return 1;
  }

  // Only the second query contributes to the difference.
  uint64 expected[NSYSCALLS] = {
    [SYS_getpid] = 2 * n,
    [SYS_uptime] = n,
    [SYS_sysstat] = 1,
  };
  uint64 total = 0;
  int failed = 0;
  for (int i = 0; i < NSYSCALLS; i++) {
    after.counts[i] -= before.counts[i];
    total += after.counts[i];
    if (after.counts[i] != expected[i]) {
      fprintf(2, "syscall %d: expected %lu, got %lu\n", i, expected[i],
              after.counts[i]);
      failed = 1;
    }
  }

  printf("Iterations: %d\n", n);
  printf("Call\tExpected\tActual\n");
  printf("getpid\t%d\t\t%lu\n", 2 * n, after.counts[SYS_getpid]);
  printf("uptime\t%d\t\t%lu\n", n, after.counts[SYS_uptime]);
  printf("sysstat\t1\t\t%lu\n", after.counts[SYS_sysstat]);
  printf("Total\t%d\t\t%lu\n", 3 * n + 1, total);
  printf("%s\n", failed ? "FAIL" : "PASS");
  return failed;
}
