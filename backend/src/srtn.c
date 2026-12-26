#include "scheduler.h"
#include <stddef.h>

static int select_process(const Process processes[],
                          int count, int current_time,
                          int running)
{
    int selected = -1;

    // Keep the current process when remaining times are equal.
    if (running >= 0 &&
        processes[running].remaining_time > 0)
        selected = running;

    for (int i = 0; i < count; i++) {
        const Process *p = &processes[i];

        if (p->arrival_time > current_time ||
            p->remaining_time <= 0)
            continue;

        if (selected == -1 ||
            p->remaining_time <
            processes[selected].remaining_time ||
            (p->remaining_time ==
             processes[selected].remaining_time &&
             selected != running &&
             p->arrival_time <
             processes[selected].arrival_time)) {
            selected = i;
        }
    }

    return selected;
}

static int find_next_arrival(const Process processes[],
                             int count, int current_time)
{
    int next_arrival = MAX_TIME;

    for (int i = 0; i < count; i++) {
        if (processes[i].arrival_time > current_time &&
            processes[i].arrival_time < next_arrival)
            next_arrival = processes[i].arrival_time;
    }

    return next_arrival;
}

bool run_srtn(Process processes[], int count,
              ScheduleResult *result)
{
    if (!validate_workload(processes, count) ||
        result == NULL || result->blocks == NULL ||
        result->block_count != 0)
        return false;

    int current_time = 0;
    int finished = 0;
    int running = -1;
    int block_start = 0;

    for (int i = 0; i < count; i++) {
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].has_started = false;
        processes[i].start_time = -1;
        processes[i].completion_time = -1;
        processes[i].state = NEW;
    }

    while (finished < count) {
        for (int i = 0; i < count; i++) {
            if (processes[i].arrival_time <= current_time &&
                processes[i].state == NEW)
                processes[i].state = READY;
        }

        int selected = select_process(
            processes, count, current_time, running
        );

        if (selected == -1) {
            int next = find_next_arrival(
                processes, count, current_time
            );

            if (!add_gantt_block(result, IDLE_PID,
                                 current_time, next))
                return false;

            current_time = next;
            continue;
        }

        // Close the previous block when the CPU changes hands.
        if (selected != running) {
            if (running != -1) {
                if (!add_gantt_block(result,
                                     processes[running].pid,
                                     block_start, current_time))
                    return false;

                processes[running].state = READY;
            }

            running = selected;
            block_start = current_time;
        }

        Process *p = &processes[running];

        if (!p->has_started) {
            p->start_time = current_time;
            p->has_started = true;
        }

        p->state = RUNNING;

        int next_arrival = find_next_arrival(
            processes, count, current_time
        );

        int duration = p->remaining_time;

        if (next_arrival - current_time < duration)
            duration = next_arrival - current_time;

        p->remaining_time -= duration;
        current_time += duration;

        if (p->remaining_time == 0) {
            if (!add_gantt_block(result, p->pid,
                                 block_start, current_time))
                return false;

            p->completion_time = current_time;
            p->state = TERMINATED;

            finished++;
            running = -1;
        }
    }

    calculate_metrics(processes, count, result);

    return true;
}
