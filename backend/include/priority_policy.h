#ifndef PRIORITY_POLICY_H
#define PRIORITY_POLICY_H

#include "scheduler.h"

typedef enum {
    PRIORITY_NONPREEMPTIVE,
    PRIORITY_PREEMPTIVE,
    PRIORITY_RR
} PriorityMode;

int effective_priority(int base, int waited, int interval);

bool run_priority_mode(Process p[], int count,
                       PriorityMode mode,
                       int quantum,
                       int interval,
                       ScheduleResult *result);

#endif
