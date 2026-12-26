#include "scheduler.h"
#include "queue.h"
#include <stddef.h>

static void sort_by_arrival(const Process processes[],
                            int order[], int count)
{
    for (int i = 0; i < count; i++)
        order[i] = i;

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
}

static bool admit_processes(Process processes[],
                            const int order[],
                            int count,
                            int *next,
                            int current_time,
                            ReadyQueue *queue)
{
    while (*next < count &&
           processes[order[*next]].arrival_time <= current_time) {
        int index = order[*next];

        if (!enqueue(queue, index))
            return false;

        processes[index].state = READY;
        (*next)++;
    }

    return true;
}

bool run_rr(Process processes[], int count,
            int quantum, ScheduleResult *result)
{
    if (!validate_workload(processes, count) ||
        quantum <= 0 ||
        result == NULL ||
        result->blocks == NULL ||
        result->block_count != 0)
        return false;

    ReadyQueue queue;
    queue_init(&queue);

    int order[MAX_PROCESSES];
    sort_by_arrival(processes, order, count);

    int current_time = 0;
    int finished = 0;
    int next = 0;

    for (int i = 0; i < count; i++) {
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].start_time = -1;
        processes[i].completion_time = -1;
        processes[i].has_started = false;
        processes[i].state = NEW;
        processes[i].time_slice_used = 0;
    }

    while (finished < count) {
        if (!admit_processes(processes, order, count,
                             &next, current_time, &queue))
            return false;

        if (queue_empty(&queue)) {
            if (next >= count)
                return false;

            int next_arrival =
                processes[order[next]].arrival_time;

            if (!add_gantt_block(result, IDLE_PID,
                                 current_time, next_arrival))
                return false;

            current_time = next_arrival;
            continue;
        }

        int index = dequeue(&queue);

        if (index < 0)
            return false;

        Process *p = &processes[index];

        if (!p->has_started) {
            p->start_time = current_time;
            p->has_started = true;
        }

        p->state = RUNNING;

        int duration = p->remaining_time < quantum
                       ? p->remaining_time
                       : quantum;

        int finish_time = current_time + duration;

        if (!add_gantt_block(result, p->pid,
                             current_time, finish_time))
            return false;

        current_time = finish_time;
        p->remaining_time -= duration;
        p->time_slice_used = duration;

        // Admit new arrivals before returning the current
        // process to the back of the ready queue.
        if (!admit_processes(processes, order, count,
                             &next, current_time, &queue))
            return false;

        if (p->remaining_time == 0) {
            p->completion_time = current_time;
            p->state = TERMINATED;
            finished++;
        } else {
            p->state = READY;

            if (!enqueue(&queue, index))
                return false;
        }
    }

    calculate_metrics(processes, count, result);

    return true;
}
