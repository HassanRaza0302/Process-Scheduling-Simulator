#include "scheduler.h"

bool run_priority_rr(Process p[], int count, int quantum,
                     ScheduleResult *result)
{
    if (!validate_workload(p, count) || quantum <= 0 ||
        !result || !result->blocks ||
        result->block_count || result->total_time)
        return false;

    int position[MAX_PROCESSES];
    int now = 0;
    int finished = 0;

    for (int i = 0; i < count; i++) {
        process_init(&p[i], p[i].pid,
                     p[i].arrival_time,
                     p[i].burst_time,
                     p[i].priority);

        // New arrivals precede expired turns at the same time.
        position[i] = 2 * p[i].arrival_time;
    }

    while (finished < count) {
        int chosen = -1;
        int next = MAX_TIME;

        for (int i = 0; i < count; i++) {
            if (p[i].remaining_time == 0)
                continue;

            if (p[i].arrival_time > now) {
                if (p[i].arrival_time < next)
                    next = p[i].arrival_time;

                continue;
            }

            p[i].state = READY;

            if (chosen < 0 ||
                p[i].priority < p[chosen].priority ||
                (p[i].priority == p[chosen].priority &&
                 position[i] < position[chosen])) {

                chosen = i;
            }
        }

        if (chosen < 0) {
            if (!add_gantt_block(result, IDLE_PID,
                                 now, next))
                return false;

            now = next;
            continue;
        }

        Process *job = &p[chosen];

        if (!job->has_started) {
            job->start_time = now;
            job->has_started = true;
        }

        job->state = RUNNING;

        int duration = quantum - job->time_slice_used;

        if (duration > job->remaining_time)
            duration = job->remaining_time;

        if (duration > next - now)
            duration = next - now;

        // Consecutive turns of the same process share one block.
        int last = result->block_count - 1;

        if (last >= 0 &&
            result->blocks[last].pid == job->pid) {

            result->blocks[last].end = now + duration;
            result->total_time = now + duration;

        } else if (!add_gantt_block(
                       result, job->pid,
                       now, now + duration)) {
            return false;
        }

        now += duration;

        job->remaining_time -= duration;
        job->time_slice_used += duration;

        if (job->remaining_time == 0) {
            job->completion_time = now;
            job->state = TERMINATED;
            finished++;

        } else {
            job->state = READY;

            if (job->time_slice_used == quantum) {
                position[chosen] = 2 * now + 1;
                job->time_slice_used = 0;
            }
        }
    }

    calculate_metrics(p, count, result);

    return true;
}
