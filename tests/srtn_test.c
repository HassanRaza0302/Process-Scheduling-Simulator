#include <stdio.h>
#include <assert.h>
#include <math.h>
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
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 2));
    assert(process_init(&p[1], 2, 1, 2, 3));
    assert(process_init(&p[2], 3, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 3, &result));

    assert(result.block_count == 4);

    check_block(&result, 0, 1, 0, 1);
    check_block(&result, 1, 2, 1, 3);
    check_block(&result, 2, 3, 3, 4);
    check_block(&result, 3, 1, 4, 8);

    int expected_ct[] = {8, 3, 4};
    int expected_tat[] = {8, 2, 2};
    int expected_wt[] = {3, 0, 1};
    int expected_rt[] = {0, 0, 1};

    printf("\nSRTN scheduling results\n");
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

    assert(fabs(result.average_waiting - 4.0 / 3) < 0.001);
    assert(fabs(result.average_turnaround - 4.0) < 0.001);
    assert(fabs(result.average_response - 1.0 / 3) < 0.001);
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
    printf("\n[PASS] Normal preemptive execution\n");
}

static void test_preemption(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 10, 1));
    assert(process_init(&p[1], 2, 2, 2, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 2, &result));

    check_block(&result, 0, 1, 0, 2);
    check_block(&result, 1, 2, 2, 4);
    check_block(&result, 2, 1, 4, 12);

    assert(p[0].waiting_time == 2);
    assert(p[0].response_time == 0);

    schedule_free(&result);
    printf("[PASS] Shorter process interrupts longer process\n");
}

static void test_multiple_interruptions(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 10, 1));
    assert(process_init(&p[1], 2, 1, 5, 1));
    assert(process_init(&p[2], 3, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 3, &result));

    check_block(&result, 0, 1, 0, 1);
    check_block(&result, 1, 2, 1, 2);
    check_block(&result, 2, 3, 2, 3);
    check_block(&result, 3, 2, 3, 7);
    check_block(&result, 4, 1, 7, 16);

    assert(p[0].completion_time == 16);
    assert(p[1].completion_time == 7);
    assert(p[2].completion_time == 3);

    schedule_free(&result);
    printf("[PASS] Multiple process interruptions\n");
}

static void test_equal_remaining(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 1));
    assert(process_init(&p[1], 2, 2, 3, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 2, &result));

    assert(result.block_count == 2);

    check_block(&result, 0, 1, 0, 5);
    check_block(&result, 1, 2, 5, 8);

    schedule_free(&result);
    printf("[PASS] Equal remaining time avoids interruption\n");
}

static void test_longer_arrival(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 2, 1, 8, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 2, &result));

    assert(result.block_count == 2);

    check_block(&result, 0, 1, 0, 3);
    check_block(&result, 1, 2, 3, 11);

    schedule_free(&result);
    printf("[PASS] Longer arrival does not interrupt\n");
}

static void test_idle_periods(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 3, 2, 1));
    assert(process_init(&p[1], 2, 8, 2, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 2, &result));

    check_block(&result, 0, IDLE_PID, 0, 3);
    check_block(&result, 1, 1, 3, 5);
    check_block(&result, 2, IDLE_PID, 5, 8);
    check_block(&result, 3, 2, 8, 10);

    assert(result.idle_time == 6);
    assert(fabs(result.cpu_utilization - 40.0) < 0.001);

    schedule_free(&result);
    printf("[PASS] CPU idle periods\n");
}

static void test_same_arrival(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 8, 1));
    assert(process_init(&p[1], 2, 0, 2, 1));
    assert(process_init(&p[2], 3, 0, 4, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 3, &result));

    check_block(&result, 0, 2, 0, 2);
    check_block(&result, 1, 3, 2, 6);
    check_block(&result, 2, 1, 6, 14);

    schedule_free(&result);
    printf("[PASS] Simultaneous arrivals\n");
}

static void test_single_process(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 7, 1));

    assert(schedule_init(&result));
    assert(run_srtn(p, 1, &result));

    assert(result.block_count == 1);
    assert(p[0].completion_time == 7);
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
    assert(process_init(&p[1], 1, 2, 4, 1));

    assert(schedule_init(&result));

    assert(!run_srtn(p, 2, &result));
    assert(!run_srtn(NULL, 0, &result));

    schedule_free(&result);
    printf("[PASS] Invalid workloads rejected\n");
}

static void test_comparison(void)
{
    Process sjf[2];
    Process srtn[2];

    ScheduleResult first;
    ScheduleResult second;

    assert(process_init(&sjf[0], 1, 0, 10, 1));
    assert(process_init(&sjf[1], 2, 1, 1, 1));

    for (int i = 0; i < 2; i++)
        srtn[i] = sjf[i];

    assert(schedule_init(&first));
    assert(schedule_init(&second));

    assert(run_sjf(sjf, 2, &first));
    assert(run_srtn(srtn, 2, &second));

    assert(fabs(first.average_waiting - 4.5) < 0.001);
    assert(fabs(second.average_waiting - 0.5) < 0.001);

    printf("[PASS] SJF and SRTN comparison\n");

    printf("\nComparison workload\n");
    printf("SJF average waiting time  : %.2f\n",
           first.average_waiting);
    printf("SRTN average waiting time : %.2f\n",
           second.average_waiting);

    schedule_free(&first);
    schedule_free(&second);
}

int main(void)
{
    test_normal();
    test_preemption();
    test_multiple_interruptions();
    test_equal_remaining();
    test_longer_arrival();
    test_idle_periods();
    test_same_arrival();
    test_single_process();
    test_invalid_input();
    test_comparison();

    printf("\nAll 10 SRTN tests passed.\n\n");

    return 0;
}
