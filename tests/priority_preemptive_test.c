#include "scheduler.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    Process p[5];
    ScheduleResult r;

    int bursts[] = {8, 4, 6, 2, 3};
    int priorities[] = {3, 1, 4, 2, 0};

    int ids[] = {1, 2, 5, 2, 4, 1, 3};
    int times[] = {0, 1, 4, 7, 8, 10, 17, 23};

    for (int i = 0; i < 5; i++) {
        assert(process_init(
            &p[i],
            i + 1,
            i,
            bursts[i],
            priorities[i]
        ));
    }

    assert(schedule_init(&r));
    assert(run_priority_preemptive(p, 5, &r));

    assert(r.block_count == 7);

    printf("\nPreemptive Priority Scheduling\n");
    printf("-------------------------------\n");

    for (int i = 0; i < 7; i++) {
        GanttBlock b = r.blocks[i];

        assert(b.pid == ids[i]);
        assert(b.start == times[i]);
        assert(b.end == times[i + 1]);

        printf("P%d  %d to %d\n",
               b.pid, b.start, b.end);
    }

    assert(p[0].start_time == 0);
    assert(p[1].start_time == 1);

    assert(fabs(r.average_waiting - 6.4) < 0.001);
    assert(fabs(r.average_turnaround - 11.0) < 0.001);

    printf("\nAverage waiting time: %.2f\n",
           r.average_waiting);

    printf("Average turnaround time: %.2f\n",
           r.average_turnaround);

    printf("\n[PASS] Higher priority preemption\n");
    printf("[PASS] Interrupted process resumption\n");
    printf("[PASS] Performance calculations\n");

    schedule_free(&r);

    assert(process_init(&p[0], 1, 2, 4, 3));
    assert(process_init(&p[1], 2, 3, 1, 3));

    assert(schedule_init(&r));
    assert(run_priority_preemptive(p, 2, &r));

    assert(r.block_count == 3);
    assert(r.idle_time == 2);

    assert(r.blocks[0].pid == IDLE_PID);
    assert(r.blocks[1].pid == 1);
    assert(r.blocks[1].end == 6);
    assert(r.blocks[2].pid == 2);
    assert(r.blocks[2].end == 7);

    schedule_free(&r);

    printf("[PASS] Equal priority avoids preemption\n");
    printf("[PASS] CPU idle time\n");

    puts("\nPreemptive priority checks passed.");

    return 0;
}
