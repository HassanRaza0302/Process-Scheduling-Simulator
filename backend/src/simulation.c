#include "simulation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *algorithm_name(Algorithm algorithm)
{
    switch (algorithm) {
        case ALGO_FCFS:
            return "FCFS";

        case ALGO_SJF:
            return "SJF";

        case ALGO_SRTN:
            return "SRTN";

        case ALGO_PRIORITY:
            return "Priority";

        case ALGO_RR:
            return "Round Robin";

        case ALGO_MLFQ:
            return "MLFQ";

        default:
            return "Unknown";
    }
}

bool run_simulation(Simulation *simulation)
{
    if (simulation == NULL)
        return false;

    simulation->success = false;

    if (!validate_workload(simulation->processes,
                           simulation->process_count))
        return false;

    if (simulation->result.blocks != NULL)
        return false;

    if (!schedule_init(&simulation->result))
        return false;

    Process *p = simulation->processes;
    int count = simulation->process_count;
    ScheduleResult *result = &simulation->result;

    bool success = false;

    switch (simulation->algorithm) {
        case ALGO_FCFS:
            success = run_fcfs(p, count, result);
            break;

        case ALGO_SJF:
            success = run_sjf(p, count, result);
            break;

        case ALGO_SRTN:
            success = run_srtn(p, count, result);
            break;

        case ALGO_PRIORITY:
            success = run_priority_mode(
                p,
                count,
                simulation->priority_mode,
                simulation->quantum,
                simulation->aging_interval,
                result
            );
            break;

        case ALGO_RR:
            success = run_rr(p, count,
                             simulation->quantum, result);
            break;

        case ALGO_MLFQ:
            success = run_mlfq(p, count, result);
            break;

        default:
            success = false;
            break;
    }

    if (!success)
        schedule_free(result);

    simulation->success = success;

    return success;
}

static void *simulation_worker(void *arg)
{
    ThreadData *data = arg;

    run_simulation(data->simulation);

    // Only the completion counter is shared between workers.
    if (pthread_mutex_lock(&data->progress->mutex) != 0) {
        data->simulation->success = false;
        return NULL;
    }

    data->progress->completed++;

    if (pthread_mutex_unlock(&data->progress->mutex) != 0) {
        fprintf(stderr, "Could not unlock progress mutex.\n");
        abort();
    }

    return NULL;
}

void free_simulations(Simulation simulations[])
{
    if (simulations == NULL)
        return;

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        schedule_free(&simulations[i].result);
        simulations[i].success = false;
    }
}

bool compare_with_priority(
                        PriorityMode priority_mode,
                        int aging_interval,
                        const Process processes[],
                        int count,
                        int quantum,
                        Simulation simulations[])
{
    if (simulations == NULL ||
        !validate_workload(processes, count) ||
        quantum <= 0)
        return false;

    pthread_t threads[ALGORITHM_COUNT];
    ThreadData data[ALGORITHM_COUNT];

    SimulationProgress progress = {0};

    int created = 0;
    bool success = true;

    // The caller supplies a zero-initialized array.
    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        if (simulations[i].result.blocks != NULL)
            return false;
    }

    if (pthread_mutex_init(&progress.mutex, NULL) != 0) {
        fprintf(stderr, "Could not initialize mutex.\n");
        return false;
    }

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        simulations[i] = (Simulation){0};

        simulations[i].algorithm = (Algorithm)i;
        simulations[i].process_count = count;
        simulations[i].quantum = quantum;
        simulations[i].priority_mode = priority_mode;
        simulations[i].aging_interval = aging_interval;

        // Each scheduling algorithm modifies its own copy.
        memcpy(simulations[i].processes,
               processes,
               (size_t)count * sizeof(Process));

        data[i].simulation = &simulations[i];
        data[i].progress = &progress;
    }

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        int status = pthread_create(
            &threads[i],
            NULL,
            simulation_worker,
            &data[i]
        );

        if (status != 0) {
            fprintf(stderr,
                    "Could not start thread for %s: %s\n",
                    algorithm_name((Algorithm)i),
                    strerror(status));

            success = false;
            break;
        }

        created++;
    }

    // Wait for every started worker before reading results.
    for (int i = 0; i < created; i++) {
        int status = pthread_join(threads[i], NULL);

        if (status != 0) {
            fprintf(stderr,
                    "Could not join thread for %s: %s\n",
                    algorithm_name((Algorithm)i),
                    strerror(status));

            abort();
        }
    }

    if (progress.completed != ALGORITHM_COUNT)
        success = false;

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        if (!simulations[i].success)
            success = false;
    }

    if (pthread_mutex_destroy(&progress.mutex) != 0)
        success = false;

    if (!success)
        free_simulations(simulations);

    return success;
}

bool compare_algorithms(const Process processes[],
                        int count,
                        int quantum,
                        Simulation simulations[])
{
    return compare_with_priority(
        PRIORITY_NONPREEMPTIVE,
        0,
        processes,
        count,
        quantum,
        simulations
    );
}
