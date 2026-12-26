#include <stdio.h>
#include <assert.h>
#include <math.h>
#include "scheduler.h"
#include "queue.h"

static void check_block(const ScheduleResult *result,
                        int index, int pid,
                        int start, int end)
{
    assert(index >= 0 && index < result->block_count);

    const GanttBlock *block = &result->blocks[index];

    assert(block->pid == pid);
    assert(block->start == start);
    assert(block->end == end);
}

static void test_normal(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 2));
    assert(process_init(&p[1], 2, 1, 2, 3));
    assert(process_init(&p[2], 3, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 3, 2, &result));

    assert(result.block_count == 5);

    check_block(&result, 0, 1, 0, 2);
    check_block(&result, 1, 2, 2, 4);
    check_block(&result, 2, 3, 4, 5);
    check_block(&result, 3, 1, 5, 7);
    check_block(&result, 4, 1, 7, 8);

    int expected_ct[] = {8, 4, 5};
    int expected_tat[] = {8, 3, 3};
    int expected_wt[] = {3, 1, 2};
    int expected_rt[] = {0, 1, 2};

    printf("\nRound Robin scheduling results\n");
    printf("Time quantum: 2\n");
    printf("-------------------------------------------\n");
    printf("PID   AT   BT   ST   CT   TAT   WT   RT\n");
    printf("-------------------------------------------\n");

    for (int i = 0; i < 3; i++) {
        assert(p[i].completion_time == expected_ct[i]);
        assert(p[i].turnaround_time == expected_tat[i]);
        assert(p[i].waiting_time == expected_wt[i]);
        assert(p[i].response_time == expected_rt[i]);
        assert(p[i].remaining_time == 0);
        assert(p[i].state == TERMINATED);

        printf("P%-4d %-4d %-4d %-4d %-4d %-5d %-4d %-4d\n",
               p[i].pid,
               p[i].arrival_time,
               p[i].burst_time,
               p[i].start_time,
               p[i].completion_time,
               p[i].turnaround_time,
               p[i].waiting_time,
               p[i].response_time);
    }

    assert(fabs(result.average_waiting - 2.0) < 0.001);
    assert(fabs(result.average_turnaround - 14.0 / 3) < 0.001);
    assert(fabs(result.average_response - 1.0) < 0.001);
    assert(fabs(result.cpu_utilization - 100.0) < 0.001);

    printf("-------------------------------------------\n");
    printf("Average waiting time    : %.2f\n",
           result.average_waiting);
    printf("Average turnaround time : %.2f\n",
           result.average_turnaround);
    printf("Average response time   : %.2f\n",
           result.average_response);
    printf("CPU utilization         : %.2f%%\n",
           result.cpu_utilization);

    printf("\nExecution timeline\n");

    for (int i = 0; i < result.block_count; i++) {
        GanttBlock block = result.blocks[i];

        printf("[%d - %d] P%d\n",
               block.start, block.end, block.pid);
    }

    schedule_free(&result);
    printf("\n[PASS] Normal Round Robin execution\n");
}

static void test_rotation(void)
{
    Process p[3];
    ScheduleResult result;

    for (int i = 0; i < 3; i++)
        assert(process_init(&p[i], i + 1, 0, 4, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 3, 2, &result));

    assert(result.block_count == 6);

    for (int i = 0; i < 6; i++)
        check_block(&result, i, i % 3 + 1,
                    i * 2, i * 2 + 2);

    schedule_free(&result);
    printf("[PASS] Fair process rotation\n");
}

static void test_quantum_one(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 2, 0, 3, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 2, 1, &result));

    assert(result.block_count == 6);

    for (int i = 0; i < 6; i++)
        check_block(&result, i, i % 2 + 1, i, i + 1);

    schedule_free(&result);
    printf("[PASS] Time quantum of one\n");
}

static void test_large_quantum(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 1));
    assert(process_init(&p[1], 2, 1, 2, 1));
    assert(process_init(&p[2], 3, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 3, 100, &result));

    assert(result.block_count == 3);

    check_block(&result, 0, 1, 0, 5);
    check_block(&result, 1, 2, 5, 7);
    check_block(&result, 2, 3, 7, 8);

    assert(fabs(result.average_waiting - 3.0) < 0.001);

    schedule_free(&result);
    printf("[PASS] Large quantum produces FCFS order\n");
}

static void test_arrival_boundary(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 1));
    assert(process_init(&p[1], 2, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 2, 2, &result));

    check_block(&result, 0, 1, 0, 2);
    check_block(&result, 1, 2, 2, 3);
    check_block(&result, 2, 1, 3, 5);
    check_block(&result, 3, 1, 5, 6);

    schedule_free(&result);
    printf("[PASS] Arrival at quantum boundary\n");
}

static void test_idle_periods(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 2, 2, 1));
    assert(process_init(&p[1], 2, 6, 2, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 2, 2, &result));

    check_block(&result, 0, IDLE_PID, 0, 2);
    check_block(&result, 1, 1, 2, 4);
    check_block(&result, 2, IDLE_PID, 4, 6);
    check_block(&result, 3, 2, 6, 8);

    assert(result.idle_time == 4);
    assert(fabs(result.cpu_utilization - 50.0) < 0.001);

    schedule_free(&result);
    printf("[PASS] CPU idle periods\n");
}

static void test_single_process(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 7, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 1, 2, &result));

    assert(result.block_count == 4);
    assert(p[0].completion_time == 7);
    assert(p[0].waiting_time == 0);
    assert(p[0].response_time == 0);

    check_block(&result, 3, 1, 6, 7);

    schedule_free(&result);
    printf("[PASS] Single process with multiple time slices\n");
}

static void test_invalid_quantum(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 4, 1));
    assert(schedule_init(&result));

    assert(!run_rr(p, 1, 0, &result));
    assert(!run_rr(p, 1, -3, &result));

    schedule_free(&result);
    printf("[PASS] Invalid time quantum rejected\n");
}

static void test_invalid_workload(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 1, 2, 4, 1));

    assert(schedule_init(&result));

    assert(!run_rr(p, 2, 2, &result));
    assert(!run_rr(NULL, 0, 2, &result));

    schedule_free(&result);
    printf("[PASS] Invalid workloads rejected\n");
}

static void test_unsorted_arrivals(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 3, 1, 1));
    assert(process_init(&p[1], 2, 0, 4, 1));
    assert(process_init(&p[2], 3, 1, 2, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, 3, 2, &result));

    check_block(&result, 0, 2, 0, 2);
    check_block(&result, 1, 3, 2, 4);
    check_block(&result, 2, 2, 4, 6);
    check_block(&result, 3, 1, 6, 7);

    schedule_free(&result);
    printf("[PASS] Unsorted arrival times\n");
}

static void test_circular_queue(void)
{
    ReadyQueue queue;
    queue_init(&queue);

    assert(queue_empty(&queue));
    assert(dequeue(&queue) == -1);

    for (int i = 0; i < MAX_PROCESSES; i++)
        assert(enqueue(&queue, i));

    assert(!enqueue(&queue, 0));

    for (int i = 0; i < MAX_PROCESSES / 2; i++)
        assert(dequeue(&queue) == i);

    for (int i = 0; i < MAX_PROCESSES / 2; i++)
        assert(enqueue(&queue, i));

    for (int i = MAX_PROCESSES / 2; i < MAX_PROCESSES; i++)
        assert(dequeue(&queue) == i);

    for (int i = 0; i < MAX_PROCESSES / 2; i++)
        assert(dequeue(&queue) == i);

    assert(queue_empty(&queue));

    printf("[PASS] Circular queue wraparound and capacity\n");
}

static void test_large_workload(void)
{
    Process p[MAX_PROCESSES];
    ScheduleResult result;

    for (int i = 0; i < MAX_PROCESSES; i++)
        assert(process_init(&p[i], i + 1, 0, 5, 1));

    assert(schedule_init(&result));
    assert(run_rr(p, MAX_PROCESSES, 1, &result));

    assert(result.block_count == MAX_PROCESSES * 5);
    assert(result.total_time == MAX_PROCESSES * 5);
    assert(result.idle_time == 0);

    for (int i = 0; i < MAX_PROCESSES; i++) {
        assert(p[i].state == TERMINATED);
        assert(p[i].remaining_time == 0);
        assert(p[i].completion_time ==
               4 * MAX_PROCESSES + i + 1);
    }

    schedule_free(&result);
    printf("[PASS] Maximum process count and timeline growth\n");
}

int main(void)
{
    test_normal();
    test_rotation();
    test_quantum_one();
    test_large_quantum();
    test_arrival_boundary();
    test_idle_periods();
    test_single_process();
    test_invalid_quantum();
    test_invalid_workload();
    test_unsorted_arrivals();
    test_circular_queue();
    test_large_workload();

    printf("\nAll 12 Round Robin tests passed.\n\n");

    return 0;
}
