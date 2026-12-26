#include "priority_policy.h"

int effective_priority(int base, int waited, int interval)
{
    if (interval <= 0 || waited <= 0)
        return base;

    int gain = waited / interval;

    return gain >= base ? 0 : base - gain;
}

bool run_priority_mode(Process p[], int count,
                       PriorityMode mode,
                       int quantum,
                       int interval,
                       ScheduleResult *result)
{
    if (interval < 0 ||
        (mode == PRIORITY_RR && quantum <= 0) ||
        (mode != PRIORITY_NONPREEMPTIVE &&
         mode != PRIORITY_PREEMPTIVE &&
         mode != PRIORITY_RR))
        return false;

    // An interval of zero disables aging.
    if (interval == 0) {
        if (mode == PRIORITY_RR)
            return run_priority_rr(
                p, count, quantum, result
            );

        if (mode == PRIORITY_PREEMPTIVE)
            return run_priority_preemptive(
                p, count, result
            );

        return run_priority(p, count, result);
    }

    if (!validate_workload(p, count) ||
        !result || !result->blocks ||
        result->block_count || result->total_time)
        return false;

    int order[MAX_PROCESSES];

    for (int i = 0; i < count; i++) {
        process_init(&p[i], p[i].pid,
                     p[i].arrival_time,
                     p[i].burst_time,
                     p[i].priority);

        order[i] = 2 * p[i].arrival_time;
    }

    int now = 0;
    int finished = 0;
    int running = -1;

    while (finished < count) {
        int chosen = -1;
        int best = 0;
        int next = MAX_TIME;

        for (int i = 0; i < count; i++) {
            if (!p[i].remaining_time)
                continue;

            if (p[i].arrival_time > now) {
                if (p[i].arrival_time < next)
                    next = p[i].arrival_time;

                continue;
            }

            int used =
                p[i].burst_time - p[i].remaining_time;

            int waited =
                now - p[i].arrival_time - used;

            int rank = effective_priority(
                p[i].priority,
                waited,
                interval
            );

            // A running process keeps its turn on a tie.
            if (chosen < 0 ||
                rank < best ||
                (rank == best &&
                 (i == running ||
                  (chosen != running &&
                   order[i] < order[chosen])))) {

                chosen = i;
                best = rank;
            }

            if (rank > 0) {
                int delay = interval - waited % interval;

                if (delay < next - now)
                    next = now + delay;
            }
        }

        if (chosen < 0) {
            if (!add_gantt_block(
                    result, IDLE_PID, now, next))
                return false;

            now = next;
            continue;
        }

        if (running >= 0 && running != chosen)
            p[running].state = READY;

        Process *job = &p[chosen];

        running = chosen;

        if (!job->has_started) {
            job->start_time = now;
            job->has_started = true;
        }

        job->state = RUNNING;

        int duration = job->remaining_time;

        if (mode != PRIORITY_NONPREEMPTIVE &&
            next - now < duration)
            duration = next - now;

        if (mode == PRIORITY_RR &&
            quantum - job->time_slice_used < duration)
            duration = quantum - job->time_slice_used;

        int last = result->block_count - 1;

        if (last >= 0 &&
            result->blocks[last].pid == job->pid) {

            result->blocks[last].end = now + duration;
            result->total_time = now + duration;

        } else if (!add_gantt_block(
                       result,
                       job->pid,
                       now,
                       now + duration)) {
            return false;
        }

        now += duration;

        job->remaining_time -= duration;

        if (mode == PRIORITY_RR)
            job->time_slice_used += duration;

        if (!job->remaining_time) {
            job->completion_time = now;
            job->state = TERMINATED;

            finished++;
            running = -1;

        } else if (mode == PRIORITY_RR &&
                   job->time_slice_used == quantum) {

            order[chosen] = 2 * now + 1;
            job->time_slice_used = 0;
            job->state = READY;
            running = -1;
        }
    }

    calculate_metrics(p, count, result);

    return true;
}
