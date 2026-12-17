#ifndef XV6_SYSSTAT_H
#define XV6_SYSSTAT_H

// Include slot zero and any holes in the dispatch table.
#define NSYSCALLS 24

struct syscall_stats {
  uint64 counts[NSYSCALLS];
};

#endif
