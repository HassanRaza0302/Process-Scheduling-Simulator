#include "scheduler.h"
#include <stddef.h>

bool run_fcfs(Process processes[], int count,
              ScheduleResult *result)
{
    if (!validate_workload(processes, count) ||
        result == NULL || result->blocks == NULL ||
        result->block_count != 0)
        return false;

    int order[MAX_PROCESSES];
    int current_time = 0;

    for (int i = 0; i < count; i++)
        order[i] = i;

    // Preserve input order when arrival times are equal.
    for (int i = 1; i < count; i++) {
        int selected = order[i];
        int j = i - 1;

        while (j >= 0 &&
               processes[order[j]].arrival_time >
               processes[selected].arrival_time) {
            order[j + 1] = order[j];
            j--;
        }

        order[j + 1] = selected;
    }

    for (int i = 0; i < count; i++) {
        Process *p = &processes[order[i]];

        if (current_time < p->arrival_time) {
            if (!add_gantt_block(result, IDLE_PID,
                                 current_time,
                                 p->arrival_time))
                return false;

            current_time = p->arrival_time;
        }

        p->state = RUNNING;
        p->start_time = current_time;
        p->has_started = true;

        int finish_time = current_time + p->burst_time;

        if (!add_gantt_block(result, p->pid,
                             current_time, finish_time))
            return false;

        current_time = finish_time;

        p->completion_time = current_time;
        p->remaining_time = 0;
        p->state = TERMINATED;
    }

    calculate_metrics(processes, count, result);

    return true;
}
