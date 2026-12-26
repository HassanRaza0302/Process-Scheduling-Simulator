#include "scheduler.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void check(ScheduleResult *r, int n,
                  int ids[], int times[])
{
    assert(r->block_count == n);

    for (int i = 0; i < n; i++) {
        GanttBlock b = r->blocks[i];

        assert(b.pid == ids[i]);
        assert(b.start == times[i]);
        assert(b.end == times[i + 1]);
    }
}

int main(void)
{
    Process p[5];
    ScheduleResult r;

    int burst[] = {4, 5, 8, 7, 3};
    int priority[] = {3, 2, 2, 1, 3};

    for (int i = 0; i < 5; i++) {
        assert(process_init(
            &p[i],
            i + 1,
            0,
            burst[i],
            priority[i]
        ));
    }

    assert(schedule_init(&r));
    assert(run_priority_rr(p, 5, 2, &r));

    check(
        &r,
        11,
        (int[]){4, 2, 3, 2, 3, 2, 3, 1, 5, 1, 5},
        (int[]){0, 7, 9, 11, 13, 15, 16, 20, 22, 24, 26, 27}
    );

    printf("\nPriority Scheduling with Round Robin\n");
    printf("Time quantum: 2 ms\n");
    printf("-------------------------------------\n");

    for (int i = 0; i < r.block_count; i++) {
        GanttBlock b = r.blocks[i];

        printf("P%d  %d to %d\n",
               b.pid, b.start, b.end);
    }

    assert(fabs(r.average_waiting - 13.8) < 0.001);
    assert(fabs(r.average_turnaround - 19.2) < 0.001);
    assert(fabs(r.average_response - 11.6) < 0.001);

    printf("\nAverage waiting time: %.2f\n",
           r.average_waiting);

    printf("Average turnaround time: %.2f\n",
           r.average_turnaround);

    printf("Average response time: %.2f\n",
           r.average_response);

    schedule_free(&r);

    puts("\n[PASS] Instructor chart and calculated averages");

    assert(process_init(&p[0], 1, 0, 4, 2));
    assert(process_init(&p[1], 2, 0, 2, 2));
    assert(process_init(&p[2], 3, 1, 1, 0));

    assert(schedule_init(&r));
    assert(run_priority_rr(p, 3, 2, &r));

    check(
        &r,
        5,
        (int[]){1, 3, 1, 2, 1},
        (int[]){0, 1, 2, 3, 5, 7}
    );

    schedule_free(&r);

    puts("[PASS] Higher priority interruption and saved quantum");

    assert(process_init(&p[0], 1, 2, 4, 1));
    assert(process_init(&p[1], 2, 4, 1, 1));

    assert(schedule_init(&r));

    assert(!run_priority_rr(p, 2, 0, &r));
    assert(!run_priority_rr(p, 2, -1, &r));

    assert(run_priority_rr(p, 2, 2, &r));

    check(
        &r,
        4,
        (int[]){0, 1, 2, 1},
        (int[]){0, 2, 4, 5, 7}
    );

    assert(r.idle_time == 2);

    schedule_free(&r);

    puts("[PASS] Idle time, boundary arrivals and invalid quanta");

    puts("\nAll Priority Round Robin checks passed.");

    return 0;
}
