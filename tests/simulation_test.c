#include "simulation.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static void prepare_workload(Process p[])
{
    assert(process_init(&p[0], 1, 0, 5, 2));
    assert(process_init(&p[1], 2, 1, 2, 3));
    assert(process_init(&p[2], 3, 2, 1, 1));
}

static void test_concurrent_execution(void)
{
    Process p[3];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    assert(compare_algorithms(p, 3, 2, simulations));

    double expected_waiting[] = {
        3.0,
        8.0 / 3,
        4.0 / 3,
        8.0 / 3,
        2.0,
        2.0
    };

    printf("\nCPU Scheduling Simulator\n");
    printf("Concurrent algorithm comparison\n");
    printf("Processes: 3 | Round Robin quantum: 2\n\n");

    printf("---------------------------------------------------------\n");
    printf("%-15s %8s %8s %8s %10s\n",
           "Algorithm", "Avg WT", "Avg TAT",
           "Avg RT", "CPU %");
    printf("---------------------------------------------------------\n");

    double lowest = simulations[0].result.average_waiting;

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        Simulation *s = &simulations[i];

        assert(s->success);
        assert(s->process_count == 3);
        assert(s->result.total_time == 8);
        assert(s->result.idle_time == 0);

        assert(fabs(s->result.average_waiting -
                    expected_waiting[i]) < 0.001);

        assert(fabs(s->result.cpu_utilization -
                    100.0) < 0.001);

        for (int j = 0; j < 3; j++) {
            assert(s->processes[j].state == TERMINATED);
            assert(s->processes[j].remaining_time == 0);
        }

        printf("%-15s %8.2f %8.2f %8.2f %9.2f%%\n",
               algorithm_name(s->algorithm),
               s->result.average_waiting,
               s->result.average_turnaround,
               s->result.average_response,
               s->result.cpu_utilization);

        if (s->result.average_waiting < lowest)
            lowest = s->result.average_waiting;
    }

    printf("---------------------------------------------------------\n");

    printf("\nLowest average waiting time: %.2f\n", lowest);

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        if (fabs(simulations[i].result.average_waiting -
                 lowest) < 0.000001) {
            printf("Best for this workload: %s\n",
                   algorithm_name(simulations[i].algorithm));
        }
    }

    assert(fabs(lowest - 4.0 / 3) < 0.001);

    free_simulations(simulations);

    printf("\n[PASS] Concurrent execution and comparison\n");
}

static void test_original_workload(void)
{
    Process p[3];
    Process original[3];

    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    memcpy(original, p, sizeof(p));

    assert(compare_algorithms(p, 3, 2, simulations));

    assert(memcmp(original, p, sizeof(p)) == 0);

    free_simulations(simulations);

    printf("[PASS] Original workload preserved\n");
}

static void test_sequential_consistency(void)
{
    Process p[3];
    Simulation concurrent[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    assert(compare_algorithms(p, 3, 2, concurrent));

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        Simulation single = {0};

        single.algorithm = (Algorithm)i;
        single.process_count = 3;
        single.quantum = 2;

        memcpy(single.processes, p, sizeof(p));

        assert(run_simulation(&single));

        ScheduleResult *a = &single.result;
        ScheduleResult *b = &concurrent[i].result;

        assert(a->block_count == b->block_count);
        assert(a->total_time == b->total_time);
        assert(a->idle_time == b->idle_time);

        assert(fabs(a->average_waiting -
                    b->average_waiting) < 0.001);

        assert(fabs(a->average_turnaround -
                    b->average_turnaround) < 0.001);

        assert(fabs(a->average_response -
                    b->average_response) < 0.001);

        for (int j = 0; j < a->block_count; j++) {
            assert(a->blocks[j].pid == b->blocks[j].pid);
            assert(a->blocks[j].start == b->blocks[j].start);
            assert(a->blocks[j].end == b->blocks[j].end);

            assert(a->blocks[j].queue_level ==
                   b->blocks[j].queue_level);
        }

        schedule_free(&single.result);
    }

    free_simulations(concurrent);

    printf("[PASS] Sequential and concurrent results match\n");
}

static void test_repeated_execution(void)
{
    Process p[3];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    double expected[] = {
        3.0, 8.0 / 3, 4.0 / 3,
        8.0 / 3, 2.0, 2.0
    };

    for (int run = 0; run < 25; run++) {
        assert(compare_algorithms(p, 3, 2, simulations));

        for (int i = 0; i < ALGORITHM_COUNT; i++) {
            assert(simulations[i].success);

            assert(fabs(simulations[i].result.average_waiting -
                        expected[i]) < 0.001);
        }

        free_simulations(simulations);
    }

    printf("[PASS] 25 repeated concurrent simulations\n");
}

static void test_invalid_inputs(void)
{
    Process p[3];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    assert(!compare_algorithms(NULL, 0, 2, simulations));
    assert(!compare_algorithms(p, 3, 0, simulations));
    assert(!compare_algorithms(p, 3, -1, simulations));
    assert(!compare_algorithms(p, 3, 2, NULL));

    p[1].pid = p[0].pid;

    assert(!compare_algorithms(p, 3, 2, simulations));

    assert(!run_simulation(NULL));

    printf("[PASS] Invalid simulation requests rejected\n");
}

static void test_large_workload(void)
{
    Process p[MAX_PROCESSES];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    int expected_time = 0;

    for (int i = 0; i < MAX_PROCESSES; i++) {
        int burst = (i % 10) + 1;

        assert(process_init(&p[i], i + 1,
                            0, burst, i % 5));

        expected_time += burst;
    }

    assert(compare_algorithms(
        p, MAX_PROCESSES, 2, simulations
    ));

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        assert(simulations[i].success);
        assert(simulations[i].result.total_time ==
               expected_time);

        for (int j = 0; j < MAX_PROCESSES; j++) {
            assert(simulations[i].processes[j].state ==
                   TERMINATED);
        }
    }

    free_simulations(simulations);

    printf("[PASS] Concurrent workload of 100 processes\n");
}

static void test_equal_results(void)
{
    Process p[1];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    assert(process_init(&p[0], 1, 0, 5, 1));

    assert(compare_algorithms(p, 1, 2, simulations));

    int tied = 0;

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        if (fabs(simulations[i].result.average_waiting)
            < 0.000001)
            tied++;
    }

    assert(tied == ALGORITHM_COUNT);

    free_simulations(simulations);

    printf("[PASS] Equal performance across all algorithms\n");
}

static void test_memory_cleanup(void)
{
    Process p[3];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    assert(compare_algorithms(p, 3, 2, simulations));

    free_simulations(simulations);

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        assert(simulations[i].result.blocks == NULL);
        assert(simulations[i].result.block_count == 0);
        assert(!simulations[i].success);
    }

    printf("[PASS] Simulation memory cleanup\n");
}

int main(void)
{
    test_concurrent_execution();
    test_original_workload();
    test_sequential_consistency();
    test_repeated_execution();
    test_invalid_inputs();
    test_large_workload();
    test_equal_results();
    test_memory_cleanup();

    printf("\nAll 8 simulation tests passed.\n\n");

    return 0;
}
