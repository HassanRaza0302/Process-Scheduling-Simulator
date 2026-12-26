#ifndef PROCESS_H
#define PROCESS_H

#include <stdbool.h>

#define MAX_PROCESSES 100
#define MLFQ_LEVELS 3

typedef enum {
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct {
    int pid;
    int arrival_time;
    int burst_time;
    int priority;

    int remaining_time;
    int start_time;
    int completion_time;

    int waiting_time;
    int turnaround_time;
    int response_time;

    ProcessState state;

    int queue_level;
    int time_slice_used;
    int queue_wait_time;

    bool has_started;
} Process;

bool process_init(Process *process, int pid,
                  int arrival_time, int burst_time,
                  int priority);

bool process_is_valid(int pid, int arrival_time,
                      int burst_time, int priority);

const char *process_state_name(ProcessState state);

#endif
