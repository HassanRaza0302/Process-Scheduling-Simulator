#include "scheduler.h"
#include <stdlib.h>

bool schedule_init(ScheduleResult *result)
{
    if (result == NULL)
        return false;

    *result = (ScheduleResult){0};

    result->capacity = 32;
    result->blocks = malloc(
        result->capacity * sizeof(GanttBlock)
    );

    return result->blocks != NULL;
}

void schedule_free(ScheduleResult *result)
{
    if (result == NULL)
        return;

    free(result->blocks);
    *result = (ScheduleResult){0};
}

bool add_gantt_block(ScheduleResult *result,
                     int pid, int start, int end)
{
    if (result == NULL || result->blocks == NULL ||
        start < 0 || end <= start || end > MAX_TIME ||
        pid < 0 || start != result->total_time)
        return false;

    if (result->block_count >= MAX_TIME)
        return false;

    if (result->block_count == result->capacity) {
        int new_capacity = result->capacity * 2;

        GanttBlock *updated = realloc(
            result->blocks,
            new_capacity * sizeof(GanttBlock)
        );

        if (updated == NULL)
            return false;

        result->blocks = updated;
        result->capacity = new_capacity;
    }

    result->blocks[result->block_count++] = (GanttBlock){
        .pid = pid,
        .start = start,
        .end = end,
        .queue_level = -1
    };

    if (pid == IDLE_PID)
        result->idle_time += end - start;

    result->total_time = end;

    return true;
}

bool validate_workload(const Process processes[], int count)
{
    if (processes == NULL || count <= 0 ||
        count > MAX_PROCESSES)
        return false;

    long long total_burst = 0;
    int latest_arrival = 0;

    for (int i = 0; i < count; i++) {
        const Process *p = &processes[i];

        if (!process_is_valid(p->pid, p->arrival_time,
                              p->burst_time, p->priority))
            return false;

        for (int j = 0; j < i; j++) {
            if (processes[j].pid == p->pid)
                return false;
        }

        total_burst += p->burst_time;

        if (p->arrival_time > latest_arrival)
            latest_arrival = p->arrival_time;
    }

    return total_burst + latest_arrival <= MAX_TIME;
}

void calculate_metrics(Process processes[], int count,
                       ScheduleResult *result)
{
    if (processes == NULL || result == NULL || count <= 0)
        return;

    double waiting = 0;
    double turnaround = 0;
    double response = 0;

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        p->turnaround_time =
            p->completion_time - p->arrival_time;

        p->waiting_time =
            p->turnaround_time - p->burst_time;

        p->response_time =
            p->start_time - p->arrival_time;

        waiting += p->waiting_time;
        turnaround += p->turnaround_time;
        response += p->response_time;
    }

    result->average_waiting = waiting / count;
    result->average_turnaround = turnaround / count;
    result->average_response = response / count;

    if (result->total_time > 0) {
        result->cpu_utilization =
            100.0 * (result->total_time - result->idle_time)
            / result->total_time;
    }
}
