#include "scheduler.h"
#include <stddef.h>

static int select_highest_priority(
    const Process processes[],
    const bool completed[],
    int count,
    int current_time)
{
    int selected = -1;

    for (int i = 0; i < count; i++) {
        const Process *p = &processes[i];

        if (completed[i] || p->arrival_time > current_time)
            continue;

        // Smaller priority numbers receive the CPU first.
        if (selected == -1 ||
            p->priority < processes[selected].priority ||
            (p->priority == processes[selected].priority &&
             p->arrival_time < processes[selected].arrival_time)) {
            selected = i;
        }
    }

    return selected;
}

bool run_priority(Process processes[], int count,
                  ScheduleResult *result)
{
    if (!validate_workload(processes, count) ||
        result == NULL || result->blocks == NULL ||
        result->block_count != 0)
        return false;

    bool completed[MAX_PROCESSES] = {false};

    int current_time = 0;
    int finished = 0;

    while (finished < count) {
        int selected = select_highest_priority(
            processes, completed, count, current_time
        );

        if (selected == -1) {
            int next_arrival = MAX_TIME;

            for (int i = 0; i < count; i++) {
                if (!completed[i] &&
                    processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }

            if (!add_gantt_block(result, IDLE_PID,
                                 current_time, next_arrival))
                return false;

            current_time = next_arrival;
            continue;
        }

        Process *p = &processes[selected];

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

        completed[selected] = true;
        finished++;
    }

    calculate_metrics(processes, count, result);

    return true;
}
