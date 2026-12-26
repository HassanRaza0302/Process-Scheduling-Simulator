#include "priority_policy.h"
#include <assert.h>
#include <stdio.h>

static void pair(PriorityMode mode,
                 int interval,
                 int expected)
{
    Process p[2];
    ScheduleResult r;

    assert(process_init(&p[0], 1, 0, 12, 1));
    assert(process_init(&p[1], 2, 0, 1, 2));

    assert(schedule_init(&r));

    assert(run_priority_mode(
        p, 2, mode, 2, interval, &r
    ));

    assert(p[1].start_time == expected);
    assert(p[1].waiting_time == expected);

    assert(p[0].priority == 1);
    assert(p[1].priority == 2);

    assert(r.total_time == 13);

    schedule_free(&r);
}

int main(void)
{
    printf("\nPriority aging tests\n");
    printf("-------------------------------\n");

    assert(effective_priority(4, 4, 5) == 4);
    assert(effective_priority(4, 5, 5) == 3);
    assert(effective_priority(4, 10, 5) == 2);
    assert(effective_priority(4, 15, 5) == 1);
    assert(effective_priority(4, 20, 5) == 0);
    assert(effective_priority(4, 25, 5) == 0);
    assert(effective_priority(4, 25, 0) == 4);

    puts("[PASS] Aging threshold and priority floor");

    pair(PRIORITY_NONPREEMPTIVE, 0, 12);
    pair(PRIORITY_PREEMPTIVE, 0, 12);
    pair(PRIORITY_RR, 0, 12);

    puts("[PASS] Aging disabled in all three modes");

    pair(PRIORITY_NONPREEMPTIVE, 5, 12);

    puts("[PASS] Non-preemptive execution preserved");

    pair(PRIORITY_PREEMPTIVE, 5, 10);

    puts("[PASS] Aging triggers preemption");

    pair(PRIORITY_PREEMPTIVE, 3, 6);

    puts("[PASS] Configurable aging interval");

    pair(PRIORITY_RR, 5, 6);

    puts("[PASS] Priority Round Robin with aging");

    puts("[PASS] Original priorities preserved");

    Process p[3];
    ScheduleResult r;

    assert(process_init(&p[0], 1, 0, 10, 0));
    assert(process_init(&p[1], 2, 0, 2, 2));
    assert(process_init(&p[2], 3, 9, 1, 1));

    assert(schedule_init(&r));

    assert(!run_priority_mode(
        p, 3, PRIORITY_RR, 0, 5, &r
    ));

    assert(!run_priority_mode(
        p, 3, PRIORITY_PREEMPTIVE, 2, -1, &r
    ));

    puts("[PASS] Invalid configuration rejected");

    assert(run_priority_mode(
        p, 3, PRIORITY_NONPREEMPTIVE, 2, 5, &r
    ));

    assert(p[1].start_time == 10);
    assert(p[2].start_time == 12);

    schedule_free(&r);

    puts("[PASS] Waiting process receives higher priority");

    printf("\nAll priority aging checks passed.\n");

    return 0;
}
