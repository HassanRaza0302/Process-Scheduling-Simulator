#include "ipc.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int passed = 0;

static json_object *field(json_object *obj, const char *key)
{
    json_object *value = NULL;

    assert(obj != NULL);
    assert(json_object_object_get_ex(obj, key, &value));
    assert(value != NULL);

    return value;
}

static json_object *item(json_object *array, int index)
{
    assert(json_object_is_type(array, json_type_array));
    assert(index >= 0);
    assert((size_t)index < json_object_array_length(array));

    return json_object_array_get_idx(array, index);
}

static void pass(const char *name)
{
    printf("[PASS] %s\n", name);
    passed++;
}

static void prepare_workload(Process p[])
{
    assert(process_init(&p[0], 1, 0, 5, 2));
    assert(process_init(&p[1], 2, 1, 2, 3));
    assert(process_init(&p[2], 3, 2, 1, 1));
}

static void test_single_response(void)
{
    Simulation s = {0};

    s.algorithm = ALGO_FCFS;
    s.process_count = 3;
    s.quantum = 2;

    prepare_workload(s.processes);

    assert(run_simulation(&s));

    json_object *root = simulation_to_json(&s);

    assert(root != NULL);
    assert(json_object_get_boolean(field(root, "ok")));

    assert(json_object_get_int(field(root, "version")) ==
           IPC_PROTOCOL_VERSION);

    assert(strcmp(json_object_get_string(
           field(root, "mode")), "single") == 0);

    json_object *results = field(root, "results");

    assert(json_object_array_length(results) == 1);

    json_object *result = item(results, 0);

    assert(strcmp(json_object_get_string(
           field(result, "algorithm")), "FCFS") == 0);

    pass("Single algorithm response");

    json_object *processes = field(result, "processes");

    assert(json_object_array_length(processes) == 3);

    json_object *p = item(processes, 0);

    assert(json_object_get_int(field(p, "pid")) == 1);
    assert(json_object_get_int(field(p, "arrival")) == 0);
    assert(json_object_get_int(field(p, "burst")) == 5);
    assert(json_object_get_int(field(p, "priority")) == 2);
    assert(json_object_get_int(field(p, "start")) == 0);
    assert(json_object_get_int(field(p, "completion")) == 5);
    assert(json_object_get_int(field(p, "waiting")) == 0);
    assert(json_object_get_int(field(p, "turnaround")) == 5);
    assert(json_object_get_int(field(p, "response")) == 0);
    assert(json_object_get_int(field(p, "remaining")) == 0);

    assert(strcmp(json_object_get_string(
           field(p, "state")), "Terminated") == 0);

    pass("Process information");

    json_object *timeline = field(result, "timeline");

    assert(json_object_array_length(timeline) == 3);

    int expected_start[] = {0, 5, 7};
    int expected_end[] = {5, 7, 8};

    for (int i = 0; i < 3; i++) {
        json_object *block = item(timeline, i);

        assert(json_object_get_int(
               field(block, "pid")) == i + 1);

        assert(json_object_get_int(
               field(block, "start")) == expected_start[i]);

        assert(json_object_get_int(
               field(block, "end")) == expected_end[i]);

        assert(json_object_get_int(
               field(block, "queue_level")) == -1);
    }

    pass("Gantt chart accuracy");

    assert(json_object_get_int(
           field(result, "total_time")) == 8);

    assert(json_object_get_int(
           field(result, "idle_time")) == 0);

    assert(fabs(json_object_get_double(
           field(result, "average_waiting")) - 3.0) < 0.001);

    assert(fabs(json_object_get_double(
           field(result, "average_turnaround")) -
           17.0 / 3) < 0.001);

    assert(fabs(json_object_get_double(
           field(result, "average_response")) - 3.0) < 0.001);

    assert(fabs(json_object_get_double(
           field(result, "cpu_utilization")) - 100.0) < 0.001);

    pass("Performance calculations");

    json_object_put(root);
    schedule_free(&s.result);
}

static void test_round_robin(void)
{
    Simulation s = {0};

    s.algorithm = ALGO_RR;
    s.process_count = 3;
    s.quantum = 3;

    prepare_workload(s.processes);

    assert(run_simulation(&s));

    json_object *root = simulation_to_json(&s);
    json_object *result = item(field(root, "results"), 0);

    assert(strcmp(json_object_get_string(
           field(result, "algorithm")), "RR") == 0);

    assert(json_object_get_int(
           field(result, "quantum")) == 3);

    json_object_put(root);
    schedule_free(&s.result);

    pass("Round Robin quantum");
}

static void test_mlfq_levels(void)
{
    Simulation s = {0};

    s.algorithm = ALGO_MLFQ;
    s.process_count = 1;
    s.quantum = 2;

    assert(process_init(&s.processes[0], 1, 0, 9, 1));
    assert(run_simulation(&s));

    json_object *root = simulation_to_json(&s);
    json_object *result = item(field(root, "results"), 0);
    json_object *timeline = field(result, "timeline");

    assert(json_object_array_length(timeline) == 3);

    for (int i = 0; i < 3; i++) {
        json_object *block = item(timeline, i);

        assert(json_object_get_int(
               field(block, "queue_level")) == i);
    }

    json_object_put(root);
    schedule_free(&s.result);

    pass("MLFQ queue levels");
}

static void test_comparison(void)
{
    Process p[3];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    prepare_workload(p);

    assert(compare_algorithms(p, 3, 2, simulations));

    json_object *root = comparison_to_json(simulations);

    assert(root != NULL);
    assert(json_object_get_boolean(field(root, "ok")));

    assert(strcmp(json_object_get_string(
           field(root, "mode")), "compare") == 0);

    json_object *results = field(root, "results");

    assert(json_object_array_length(results) ==
           ALGORITHM_COUNT);

    const char *names[] = {
        "FCFS", "SJF", "SRTN",
        "Priority", "RR", "MLFQ"
    };

    double expected[] = {
        3.0, 8.0 / 3, 4.0 / 3,
        8.0 / 3, 2.0, 2.0
    };

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        json_object *result = item(results, i);

        assert(strcmp(json_object_get_string(
               field(result, "algorithm")), names[i]) == 0);

        assert(fabs(json_object_get_double(
               field(result, "average_waiting")) -
               expected[i]) < 0.001);

        assert(json_object_array_length(
               field(result, "processes")) == 3);
    }

    pass("All six algorithm results");

    json_object *winners = field(root, "winners");

    assert(json_object_array_length(winners) == 1);

    assert(strcmp(json_object_get_string(
           item(winners, 0)), "SRTN") == 0);

    assert(fabs(json_object_get_double(
           field(root, "lowest_average_waiting")) -
           4.0 / 3) < 0.001);

    pass("Best algorithm identification");

    json_object_put(root);
    free_simulations(simulations);
}

static void test_tied_winners(void)
{
    Process p[1];
    Simulation simulations[ALGORITHM_COUNT] = {0};

    assert(process_init(&p[0], 1, 0, 5, 1));
    assert(compare_algorithms(p, 1, 2, simulations));

    json_object *root = comparison_to_json(simulations);
    json_object *winners = field(root, "winners");

    assert(json_object_array_length(winners) ==
           ALGORITHM_COUNT);

    assert(json_object_get_double(
           field(root, "lowest_average_waiting")) == 0.0);

    json_object_put(root);
    free_simulations(simulations);

    pass("Tied winners");
}

static void test_error_response(void)
{
    json_object *root =
        create_error_response("Invalid process information.");

    assert(root != NULL);
    assert(!json_object_get_boolean(field(root, "ok")));

    assert(strcmp(json_object_get_string(
           field(root, "error")),
           "Invalid process information.") == 0);

    json_object_put(root);

    pass("Error response generation");
}

static void test_invalid_simulation(void)
{
    json_object *root = simulation_to_json(NULL);

    assert(root != NULL);
    assert(!json_object_get_boolean(field(root, "ok")));

    json_object_put(root);

    Simulation failed = {0};

    root = simulation_to_json(&failed);

    assert(root != NULL);
    assert(!json_object_get_boolean(field(root, "ok")));

    json_object_put(root);

    pass("Invalid simulation handling");
}

static void test_large_response(void)
{
    Simulation s = {0};

    s.algorithm = ALGO_RR;
    s.process_count = MAX_PROCESSES;
    s.quantum = 1;

    for (int i = 0; i < MAX_PROCESSES; i++) {
        assert(process_init(&s.processes[i],
                            i + 1, 0, 5, i % 4));
    }

    assert(run_simulation(&s));

    json_object *root = simulation_to_json(&s);

    assert(root != NULL);

    const char *text = json_object_to_json_string_ext(
        root, JSON_C_TO_STRING_PLAIN
    );

    assert(text != NULL);

    json_object *parsed = json_tokener_parse(text);

    assert(parsed != NULL);

    json_object *result = item(field(parsed, "results"), 0);

    assert(json_object_array_length(
           field(result, "processes")) == MAX_PROCESSES);

    assert(json_object_array_length(
           field(result, "timeline")) == MAX_PROCESSES * 5);

    assert(json_object_get_int(
           field(result, "total_time")) == MAX_PROCESSES * 5);

    json_object_put(parsed);
    json_object_put(root);
    schedule_free(&s.result);

    pass("Large workload serialization");
}

int main(void)
{
    printf("\nJSON response tests\n");
    printf("-------------------\n");

    test_single_response();
    test_round_robin();
    test_mlfq_levels();
    test_comparison();
    test_tied_winners();
    test_error_response();
    test_invalid_simulation();
    test_large_response();

    assert(passed == 12);

    printf("\nAll %d JSON response tests passed.\n\n",
           passed);

    return 0;
}
