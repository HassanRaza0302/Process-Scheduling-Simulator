#include "mlfq.h"
#include <stddef.h>

static const int quantum[MLFQ_LEVELS] = {
    MLFQ_Q0_QUANTUM,
    MLFQ_Q1_QUANTUM,
    MLFQ_Q2_QUANTUM
};

static bool join_queue(Process p[], ReadyQueue q[],
                       int i, int level)
{
    if (!enqueue(&q[level], i))
        return false;

    p[i].state = READY;
    p[i].queue_level = level;
    p[i].queue_wait_time = 0;
    p[i].time_slice_used = 0;

    return true;
}

static bool age_waiters(Process p[], ReadyQueue q[],
                        int running, int elapsed)
{
    // Visit each original entry once so a process cannot
    // receive two promotions during the same update.
    for (int level = 1; level < MLFQ_LEVELS; level++) {
        int count = q[level].size;

        for (int n = 0; n < count; n++) {
            int i = dequeue(&q[level]);

            if (i < 0)
                return false;

            if (i != running)
                p[i].queue_wait_time += elapsed;

            if (p[i].queue_wait_time >= MLFQ_AGING_THRESHOLD) {
                if (!join_queue(p, q, i, level - 1))
                    return false;
            } else if (!enqueue(&q[level], i)) {
                return false;
            }
        }
    }

    return true;
}

bool run_mlfq(Process p[], int count, ScheduleResult *result)
{
    if (!validate_workload(p, count) ||
        !result || !result->blocks ||
        result->block_count != 0 ||
        result->total_time != 0)
        return false;

    ReadyQueue q[MLFQ_LEVELS] = {0};

    for (int i = 0; i < count; i++) {
        process_init(&p[i], p[i].pid,
                     p[i].arrival_time,
                     p[i].burst_time,
                     p[i].priority);
    }

    int now = 0;
    int finished = 0;
    int previous = -1;

    while (finished < count) {
        int next_arrival = MAX_TIME;

        for (int i = 0; i < count; i++) {
            if (p[i].state != NEW)
                continue;

            if (p[i].arrival_time <= now) {
                if (!join_queue(p, q, i, 0))
                    return false;
            } else if (p[i].arrival_time < next_arrival) {
                next_arrival = p[i].arrival_time;
            }
        }

        int level = 0;

        while (level < MLFQ_LEVELS &&
               queue_empty(&q[level]))
            level++;

        if (level == MLFQ_LEVELS) {
            if (!add_gantt_block(result, IDLE_PID,
                                 now, next_arrival))
                return false;

            now = next_arrival;
            continue;
        }

        // Keep the running process at the front until
        // it finishes its turn or completes execution.
        int i = q[level].items[q[level].front];
        Process *job = &p[i];

        if (previous >= 0 && previous != i)
            p[previous].state = READY;

        if (!job->has_started) {
            job->start_time = now;
            job->has_started = true;
        }

        job->state = RUNNING;
        job->queue_wait_time = 0;

        int duration = quantum[level] - job->time_slice_used;

        if (job->remaining_time < duration)
            duration = job->remaining_time;

        if (next_arrival - now < duration)
            duration = next_arrival - now;

        // Check whether a waiting process will earn
        // a promotion before this time slice ends.
        for (int j = 0; j < count; j++) {
            if (p[j].state == READY &&
                p[j].queue_level > 0) {

                int until_promotion =
                    MLFQ_AGING_THRESHOLD -
                    p[j].queue_wait_time;

                if (until_promotion < duration)
                    duration = until_promotion;
            }
        }

        if (duration <= 0)
            return false;

        if (previous == i) {
            result->blocks[result->block_count - 1].end =
                now + duration;

            result->total_time = now + duration;
        } else {
            if (!add_gantt_block(result, job->pid,
                                 now, now + duration))
                return false;

            result->blocks[result->block_count - 1].queue_level =
                level;
        }

        now += duration;

        job->remaining_time -= duration;
        job->time_slice_used += duration;

        if (!age_waiters(p, q, i, duration))
            return false;

        previous = i;

        if (job->remaining_time == 0 ||
            job->time_slice_used == quantum[level]) {

            if (dequeue(&q[level]) != i)
                return false;

            previous = -1;

            if (job->remaining_time == 0) {
                job->completion_time = now;
                job->state = TERMINATED;
                finished++;
            } else {
                int dest = level < MLFQ_LEVELS - 1
                           ? level + 1
                           : level;

                if (!join_queue(p, q, i, dest))
                    return false;
            }
        }
    }

    calculate_metrics(p, count, result);

    return true;
}
