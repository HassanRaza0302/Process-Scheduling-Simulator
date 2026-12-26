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

static void print_results(const Process p[], int count,
                          const ScheduleResult *result)
{
    printf("\nFCFS scheduling results\n");
    printf("------------------------------------------------\n");
    printf("PID   AT   BT   ST   CT   TAT   WT   RT\n");
    printf("------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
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

    printf("------------------------------------------------\n");
    printf("Average waiting time    : %.2f\n",
           result->average_waiting);
    printf("Average turnaround time : %.2f\n",
           result->average_turnaround);
    printf("Average response time   : %.2f\n",
           result->average_response);
    printf("CPU utilization         : %.2f%%\n",
           result->cpu_utilization);

    printf("\nExecution timeline\n");

    for (int i = 0; i < result->block_count; i++) {
        const GanttBlock *b = &result->blocks[i];

        if (b->pid == IDLE_PID)
            printf("[%d - %d] Idle\n", b->start, b->end);
        else
            printf("[%d - %d] P%d\n",
                   b->start, b->end, b->pid);
    }

    printf("\n");
}

static void test_normal(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 5, 2));
    assert(process_init(&p[1], 2, 1, 2, 3));
    assert(process_init(&p[2], 3, 2, 1, 1));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 3, &result));

    assert(result.block_count == 3);

    check_block(&result, 0, 1, 0, 5);
    check_block(&result, 1, 2, 5, 7);
    check_block(&result, 2, 3, 7, 8);

    int expected_ct[] = {5, 7, 8};
    int expected_tat[] = {5, 6, 6};
    int expected_wt[] = {0, 4, 5};

    for (int i = 0; i < 3; i++) {
        assert(p[i].completion_time == expected_ct[i]);
        assert(p[i].turnaround_time == expected_tat[i]);
        assert(p[i].waiting_time == expected_wt[i]);
        assert(p[i].response_time == expected_wt[i]);
        assert(p[i].remaining_time == 0);
        assert(p[i].state == TERMINATED);
    }

    assert(fabs(result.average_waiting - 3.0) < 0.001);
    assert(fabs(result.average_turnaround - 17.0 / 3) < 0.001);
    assert(fabs(result.average_response - 3.0) < 0.001);
    assert(fabs(result.cpu_utilization - 100.0) < 0.001);

    print_results(p, 3, &result);

    schedule_free(&result);
    printf("[PASS] Normal execution\n");
}

static void test_same_arrival(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 3, 0, 4, 1));
    assert(process_init(&p[1], 1, 0, 2, 2));
    assert(process_init(&p[2], 2, 0, 3, 3));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 3, &result));

    check_block(&result, 0, 3, 0, 4);
    check_block(&result, 1, 1, 4, 6);
    check_block(&result, 2, 2, 6, 9);

    schedule_free(&result);
    printf("[PASS] Simultaneous arrivals\n");
}

static void test_initial_idle(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 3, 2, 1));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 1, &result));

    assert(result.block_count == 2);

    check_block(&result, 0, IDLE_PID, 0, 3);
    check_block(&result, 1, 1, 3, 5);

    assert(result.idle_time == 3);
    assert(p[0].waiting_time == 0);
    assert(fabs(result.cpu_utilization - 40.0) < 0.001);

    schedule_free(&result);
    printf("[PASS] Initial CPU idle time\n");
}

static void test_middle_idle(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 2, 1));
    assert(process_init(&p[1], 2, 5, 3, 1));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 2, &result));

    check_block(&result, 0, 1, 0, 2);
    check_block(&result, 1, IDLE_PID, 2, 5);
    check_block(&result, 2, 2, 5, 8);

    assert(result.idle_time == 3);
    assert(result.total_time == 8);
    assert(fabs(result.cpu_utilization - 62.5) < 0.001);

    schedule_free(&result);
    printf("[PASS] CPU idle between processes\n");
}

static void test_unsorted(void)
{
    Process p[3];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 5, 2, 1));
    assert(process_init(&p[1], 2, 0, 3, 2));
    assert(process_init(&p[2], 3, 2, 2, 3));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 3, &result));

    check_block(&result, 0, 2, 0, 3);
    check_block(&result, 1, 3, 3, 5);
    check_block(&result, 2, 1, 5, 7);

    assert(p[0].pid == 1);
    assert(p[1].pid == 2);
    assert(p[2].pid == 3);

    schedule_free(&result);
    printf("[PASS] Unsorted process input\n");
}

static void test_single_process(void)
{
    Process p[1];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 10, 1));

    assert(schedule_init(&result));
    assert(run_fcfs(p, 1, &result));

    assert(p[0].completion_time == 10);
    assert(p[0].waiting_time == 0);
    assert(p[0].turnaround_time == 10);
    assert(p[0].response_time == 0);
    assert(result.block_count == 1);

    schedule_free(&result);
    printf("[PASS] Single process execution\n");
}

static void test_duplicate_pid(void)
{
    Process p[2];
    ScheduleResult result;

    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 1, 2, 4, 2));

    assert(schedule_init(&result));
    assert(!run_fcfs(p, 2, &result));

    schedule_free(&result);
    printf("[PASS] Duplicate PID rejected\n");
}

static void test_empty_queue(void)
{
    ScheduleResult result;

    assert(schedule_init(&result));
    assert(!run_fcfs(NULL, 0, &result));

    schedule_free(&result);
    printf("[PASS] Empty queue rejected\n");
}

int main(void)
{
    test_normal();
    test_same_arrival();
    test_initial_idle();
    test_middle_idle();
    test_unsorted();
    test_single_process();
    test_duplicate_pid();
    test_empty_queue();

    printf("\nAll 8 FCFS tests passed.\n\n");

    return 0;
}
