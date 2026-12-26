#include "ipc.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool integer(json_object *obj, const char *key,
                    int min, int *out)
{
    json_object *v = NULL;

    if (!json_object_object_get_ex(obj, key, &v) ||
        !json_object_is_type(v, json_type_int))
        return false;

    int64_t n = json_object_get_int64(v);

    if (n < min || n > INT_MAX)
        return false;

    *out = (int)n;

    return true;
}

static bool matches(json_object *obj, const char *key,
                    const char *text)
{
    json_object *v = NULL;

    return json_object_object_get_ex(obj, key, &v) &&
           json_object_is_type(v, json_type_string) &&
           (size_t)json_object_get_string_len(v) == strlen(text) &&
           strcmp(json_object_get_string(v), text) == 0;
}

static const char *decode(json_object *root,
                          SimulationRequest *r)
{
    static const char *const names[ALGORITHM_COUNT] = {
        "FCFS",
        "SJF",
        "SRTN",
        "Priority",
        "RR",
        "MLFQ"
    };

    int version;

    if (!json_object_is_type(root, json_type_object))
        return "Expected a JSON object.";

    if (!integer(root, "version", 1, &version) ||
        version != IPC_PROTOCOL_VERSION)
        return "Expected protocol version 1.";

    if (matches(root, "mode", "compare")) {
        r->mode = MODE_COMPARE;
    } else if (matches(root, "mode", "single")) {
        r->mode = MODE_SINGLE;

        int i = 0;

        while (i < ALGORITHM_COUNT &&
               !matches(root, "algorithm", names[i]))
            i++;

        if (i == ALGORITHM_COUNT)
            return "Missing or unknown algorithm.";

        r->algorithm = (Algorithm)i;
    } else {
        return "Mode must be single or compare.";
    }

    json_object *v = NULL;

    // Use a two-unit quantum when none is supplied.
    r->quantum = 2;

    if (json_object_object_get_ex(root, "quantum", &v) &&
        !integer(root, "quantum", 1, &r->quantum))
        return "Quantum must be a positive integer.";

    r->priority_mode = PRIORITY_NONPREEMPTIVE;
    r->aging_interval = 0;

    if (json_object_object_get_ex(root, "priority_mode", &v)) {
        if (matches(root, "priority_mode", "nonpreemptive")) {
            r->priority_mode = PRIORITY_NONPREEMPTIVE;
        } else if (matches(root, "priority_mode", "preemptive")) {
            r->priority_mode = PRIORITY_PREEMPTIVE;
        } else if (matches(root, "priority_mode", "rr")) {
            r->priority_mode = PRIORITY_RR;
        } else {
            return "Unknown priority scheduling mode.";
        }
    }

    if (json_object_object_get_ex(root, "aging_interval", &v) &&
        !integer(root, "aging_interval", 0, &r->aging_interval))
        return "Aging interval must be a non-negative integer.";

    json_object *rows = NULL;

    if (!json_object_object_get_ex(root, "processes", &rows) ||
        !json_object_is_type(rows, json_type_array))
        return "Expected a processes array.";

    size_t count = json_object_array_length(rows);

    if (count == 0 || count > MAX_PROCESSES)
        return "Enter between 1 and 100 processes.";

    r->process_count = (int)count;

    for (size_t i = 0; i < count; i++) {
        json_object *row = json_object_array_get_idx(rows, i);

        int pid;
        int arrival;
        int burst;
        int priority;

        if (!json_object_is_type(row, json_type_object) ||
            !integer(row, "pid", 1, &pid) ||
            !integer(row, "arrival", 0, &arrival) ||
            !integer(row, "burst", 1, &burst) ||
            !integer(row, "priority", 0, &priority))
            return "Invalid or missing PID, arrival, burst or priority.";

        for (size_t j = 0; j < i; j++) {
            if (r->processes[j].pid == pid)
                return "Duplicate PID.";
        }

        if (!process_init(&r->processes[i], pid,
                          arrival, burst, priority))
            return "Could not initialize process.";
    }

    if (!validate_workload(r->processes, r->process_count))
        return "Workload exceeds the simulation limit.";

    return NULL;
}

bool parse_request(const char *message,
                   SimulationRequest *request,
                   char *error,
                   size_t error_size)
{
    const char *problem = "Missing or oversized request.";

    SimulationRequest tmp = {0};

    if (message && request &&
        strlen(message) <= MAX_REQUEST_SIZE) {

        struct json_tokener *tok = json_tokener_new();

        if (tok) {
            json_tokener_set_flags(
                tok,
                JSON_TOKENER_STRICT |
                JSON_TOKENER_VALIDATE_UTF8
            );

            json_object *root =
                json_tokener_parse_ex(tok, message, -1);

            problem =
                json_tokener_get_error(tok) == json_tokener_success
                ? decode(root, &tmp)
                : "Invalid JSON.";

            json_object_put(root);
            json_tokener_free(tok);
        } else {
            problem = "Could not allocate JSON parser.";
        }
    }

    if (error && error_size)
        snprintf(error, error_size, "%s",
                 problem ? problem : "");

    if (problem)
        return false;

    *request = tmp;

    return true;
}
