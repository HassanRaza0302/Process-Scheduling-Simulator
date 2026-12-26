#ifndef SIMULATION_H
#define SIMULATION_H

#include "scheduler.h"
#include "priority_policy.h"
#include <pthread.h>

typedef enum {
    ALGO_FCFS,
    ALGO_SJF,
    ALGO_SRTN,
    ALGO_PRIORITY,
    ALGO_RR,
    ALGO_MLFQ,
    ALGORITHM_COUNT
} Algorithm;

typedef struct {
    Algorithm algorithm;
    Process processes[MAX_PROCESSES];
    int process_count;
    int quantum;
    PriorityMode priority_mode;
    int aging_interval;
    ScheduleResult result;
    bool success;
} Simulation;

typedef struct {
    int completed;
    pthread_mutex_t mutex;
} SimulationProgress;

typedef struct {
    Simulation *simulation;
    SimulationProgress *progress;
} ThreadData;

const char *algorithm_name(Algorithm algorithm);

bool run_simulation(Simulation *simulation);

bool compare_algorithms(const Process processes[],
                        int count,
                        int quantum,
                        Simulation simulations[]);

void free_simulations(Simulation simulations[]);

bool compare_with_priority(
    PriorityMode priority_mode,
    int aging_interval,
    const Process processes[],
    int count,
    int quantum,
    Simulation simulations[]
);

#endif
