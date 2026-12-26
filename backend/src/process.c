#include "process.h"
#include <stddef.h>

bool process_is_valid(int pid, int arrival_time,
                      int burst_time, int priority)
{
    return pid > 0 &&
           arrival_time >= 0 &&
           burst_time > 0 &&
           priority >= 0;
}

bool process_init(Process *process, int pid,
                  int arrival_time, int burst_time,
                  int priority)
{
    if (process == NULL ||
        !process_is_valid(pid, arrival_time, burst_time, priority)) {
        return false;
    }

    *process = (Process){
        .pid = pid,
        .arrival_time = arrival_time,
        .burst_time = burst_time,
        .priority = priority,

        .remaining_time = burst_time,
        .start_time = -1,
        .completion_time = -1,

        .waiting_time = 0,
        .turnaround_time = 0,
        .response_time = -1,

        .state = NEW,

        .queue_level = 0,
        .time_slice_used = 0,
        .queue_wait_time = 0,

        .has_started = false
    };

    return true;
}

const char *process_state_name(ProcessState state)
{
    switch (state) {
        case NEW:
            return "New";

        case READY:
            return "Ready";

        case RUNNING:
            return "Running";

        case WAITING:
            return "Waiting";

        case TERMINATED:
            return "Terminated";

        default:
            return "Unknown";
    }
}
