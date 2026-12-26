#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <limits.h>
#include "scheduler.h"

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
    Process p[4];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 4, 3));
    assert(process_init(&p[1], 2, 1, 3, 1));
    assert(process_init(&p[2], 3, 2, 2, 2));
    assert(process_init(&p[3], 4, 3, 1, 0));

    assert(schedule_init(&result));
    assert(run_priority(p, 4, &result));

    assert(result.block_count == 4);

    check_block(&result, 0, 1, 0, 4);
    check_block(&result, 1, 4, 4, 5);
    check_block(&result, 2, 2, 5, 8);
    check_block(&result, 3, 3, 8, 10);

    int expected_ct[] = {4, 8, 10, 5};
    int expected_tat[] = {4, 7, 8, 2};
    int expected_wt[] = {0, 4, 6, 1};

    printf("\nPriority scheduling results\n");
    printf("------------------------------------------------\n");
    printf("PID   AT   BT   PR   ST   CT   TAT   WT   RT\n");
    printf("------------------------------------------------\n");

    for (int i = 0; i < 4; i++) {
        assert(p[i].completion_time == expected_ct[i]);
        assert(p[i].turnaround_time == expected_tat[i]);
        assert(p[i].waiting_time == expected_wt[i]);
        assert(p[i].response_time == expected_wt[i]);
        assert(p[i].remaining_time == 0);
        assert(p[i].state == TERMINATED);

        printf("P%-4d %-4d %-4d %-4d %-4d %-4d %-5d %-4d %-4d\n",
               p[i].pid,
               p[i].arrival_time,
               p[i].burst_time,
               p[i].priority,
               p[i].start_time,
               p[i].completion_time,
               p[i].turnaround_time,
               p[i].waiting_time,
               p[i].response_time);
    }

    assert(fabs(result.average_waiting - 2.75) < 0.001);
    assert(fabs(result.average_turnaround - 5.25) < 0.001);
    assert(fabs(result.average_response - 2.75) < 0.001);
    assert(fabs(result.cpu_utilization - 100.0) < 0.001);

    printf("------------------------------------------------\n");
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
    printf("\n[PASS] Normal priority scheduling\n");
}

static void test_priority_order(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 2, 3));
    assert(process_init(&p[1], 2, 0, 4, 1));
    assert(process_init(&p[2], 3, 0, 3, 2));

    assert(schedule_init(&result));
    assert(run_priority(p, 3, &result));

    check_block(&result, 0, 2, 0, 4);
    check_block(&result, 1, 3, 4, 7);
    check_block(&result, 2, 1, 7, 9);

    schedule_free(&result);
    printf("[PASS] Highest priority selected first\n");
}

static void test_non_preemption(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 8, 5));
    assert(process_init(&p[1], 2, 1, 2, 0));

    assert(schedule_init(&result));
    assert(run_priority(p, 2, &result));

    check_block(&result, 0, 1, 0, 8);
    check_block(&result, 1, 2, 8, 10);

    assert(p[1].waiting_time == 7);

    schedule_free(&result);
    printf("[PASS] Non-preemptive execution\n");
}

static void test_equal_priority(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 1));
    assert(process_init(&p[1], 2, 2, 2, 2));
    assert(process_init(&p[2], 3, 1, 3, 2));

    assert(schedule_init(&result));
    assert(run_priority(p, 3, &result));

    check_block(&result, 0, 1, 0, 5);
    check_block(&result, 1, 3, 5, 8);
    check_block(&result, 2, 2, 8, 10);

    schedule_free(&result);
    printf("[PASS] Equal priority arrival tie-break\n");
}

static void test_equal_arrival(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 3, 0, 2, 1));
    assert(process_init(&p[1], 1, 0, 4, 1));
    assert(process_init(&p[2], 2, 0, 1, 1));

    assert(schedule_init(&result));
    assert(run_priority(p, 3, &result));

    check_block(&result, 0, 3, 0, 2);
    check_block(&result, 1, 1, 2, 6);
    check_block(&result, 2, 2, 6, 7);

    schedule_free(&result);
    printf("[PASS] Input order preserved for equal priorities\n");
}

static void test_idle_time(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 2, 3, 3));
    assert(process_init(&p[1], 2, 8, 2, 1));

    assert(schedule_init(&result));
    assert(run_priority(p, 2, &result));

    check_block(&result, 0, IDLE_PID, 0, 2);
    check_block(&result, 1, 1, 2, 5);
    check_block(&result, 2, IDLE_PID, 5, 8);
    check_block(&result, 3, 2, 8, 10);

    assert(result.idle_time == 5);
    assert(fabs(result.cpu_utilization - 50.0) < 0.001);

    schedule_free(&result);
    printf("[PASS] CPU idle periods\n");
}

static void test_priority_limits(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, INT_MAX));
    assert(process_init(&p[1], 2, 0, 2, 0));

    assert(schedule_init(&result));
    assert(run_priority(p, 2, &result));

    check_block(&result, 0, 2, 0, 2);
    check_block(&result, 1, 1, 2, 5);

    schedule_free(&result);
    printf("[PASS] Minimum and maximum priority values\n");
}

static void test_single_process(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 6, 3));

    assert(schedule_init(&result));
    assert(run_priority(p, 1, &result));

    assert(result.block_count == 1);
    assert(p[0].completion_time == 6);
    assert(p[0].waiting_time == 0);
    assert(p[0].response_time == 0);

    schedule_free(&result);
    printf("[PASS] Single process execution\n");
}

static void test_invalid_input(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 1, 2, 4, 2));

    assert(schedule_init(&result));

    assert(!run_priority(p, 2, &result));
    assert(!run_priority(NULL, 0, &result));
    assert(!process_init(&p[0], 1, 0, 3, -1));

    schedule_free(&result);
    printf("[PASS] Invalid workloads rejected\n");
}

static void test_comparison(void)
{
    Process sjf[2];
    Process priority[2];

    ScheduleResult first;
    ScheduleResult second;

    assert(process_init(&sjf[0], 1, 0, 8, 1));
    assert(process_init(&sjf[1], 2, 0, 2, 5));

    for (int i = 0; i < 2; i++)
        priority[i] = sjf[i];

    assert(schedule_init(&first));
    assert(schedule_init(&second));

    assert(run_sjf(sjf, 2, &first));
    assert(run_priority(priority, 2, &second));

    assert(first.blocks[0].pid == 2);
    assert(second.blocks[0].pid == 1);

    assert(fabs(first.average_waiting - 1.0) < 0.001);
    assert(fabs(second.average_waiting - 4.0) < 0.001);

    printf("[PASS] SJF and Priority comparison\n");

    printf("\nComparison workload\n");
    printf("SJF average waiting time      : %.2f\n",
           first.average_waiting);
    printf("Priority average waiting time : %.2f\n",
           second.average_waiting);

    schedule_free(&first);
    schedule_free(&second);
}

int main(void)
{
    test_normal();
    test_priority_order();
    test_non_preemption();
    test_equal_priority();
    test_equal_arrival();
    test_idle_time();
    test_priority_limits();
    test_single_process();
    test_invalid_input();
    test_comparison();

    printf("\nAll 10 Priority tests passed.\n\n");

    return 0;
}
