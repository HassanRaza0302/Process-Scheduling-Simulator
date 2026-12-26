#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

#define MAX_TIME 1000000
#define IDLE_PID 0

typedef struct {
    int pid;
    int start;
    int end;
    int queue_level;
} GanttBlock;

typedef struct {
    GanttBlock *blocks;
    int block_count;
    int capacity;

    double average_waiting;
    double average_turnaround;
    double average_response;
    double cpu_utilization;

    int total_time;
    int idle_time;
} ScheduleResult;

bool schedule_init(ScheduleResult *result);

void schedule_free(ScheduleResult *result);

bool add_gantt_block(ScheduleResult *result,
                     int pid, int start, int end);

bool validate_workload(const Process processes[], int count);

void calculate_metrics(Process processes[], int count,
                       ScheduleResult *result);

bool run_fcfs(Process processes[], int count,
              ScheduleResult *result);

bool run_sjf(Process processes[], int count, ScheduleResult *result);

bool run_srtn(Process processes[], int count, ScheduleResult *result);

bool run_priority(Process processes[], int count, ScheduleResult *result);

bool run_rr(Process processes[], int count, int quantum, ScheduleResult *result);

bool run_mlfq(Process processes[], int count, ScheduleResult *result);

bool run_priority_preemptive(Process processes[], int count, ScheduleResult *result);

bool run_priority_rr(Process processes[], int count, int quantum, ScheduleResult *result);

#endif
