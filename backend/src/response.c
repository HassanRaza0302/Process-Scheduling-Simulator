#include "ipc.h"

// Both helpers take ownership of the new value.
static bool put(json_object *obj, const char *key,
                json_object *value)
{
    if (!value)
        return false;

    if (json_object_object_add(obj, key, value) == 0)
        return true;

    json_object_put(value);
    return false;
}

static bool append(json_object *array, json_object *value)
{
    if (!value)
        return false;

    if (json_object_array_add(array, value) == 0)
        return true;

    json_object_put(value);
    return false;
}

static const char *code(Algorithm a)
{
    return a == ALGO_RR ? "RR" : algorithm_name(a);
}

static json_object *process_json(const Process *p)
{
    json_object *o = json_object_new_object();

    if (!o ||
        !put(o, "pid", json_object_new_int(p->pid)) ||
        !put(o, "arrival", json_object_new_int(p->arrival_time)) ||
        !put(o, "burst", json_object_new_int(p->burst_time)) ||
        !put(o, "priority", json_object_new_int(p->priority)) ||
        !put(o, "start", json_object_new_int(p->start_time)) ||
        !put(o, "completion", json_object_new_int(p->completion_time)) ||
        !put(o, "turnaround", json_object_new_int(p->turnaround_time)) ||
        !put(o, "waiting", json_object_new_int(p->waiting_time)) ||
        !put(o, "response", json_object_new_int(p->response_time)) ||
        !put(o, "remaining", json_object_new_int(p->remaining_time)) ||
        !put(o, "state",
             json_object_new_string(process_state_name(p->state)))) {

        json_object_put(o);
        return NULL;
    }

    return o;
}

static json_object *block_json(const GanttBlock *b)
{
    json_object *o = json_object_new_object();

    if (!o ||
        !put(o, "pid", json_object_new_int(b->pid)) ||
        !put(o, "start", json_object_new_int(b->start)) ||
        !put(o, "end", json_object_new_int(b->end)) ||
        !put(o, "queue_level",
             json_object_new_int(b->queue_level))) {

        json_object_put(o);
        return NULL;
    }

    return o;
}

static json_object *result_json(const Simulation *s)
{
    const ScheduleResult *r = &s->result;

    if (!s->success || !r->blocks ||
        r->block_count <= 0 ||
        r->block_count > r->capacity ||
        s->process_count < 1 ||
        s->process_count > MAX_PROCESSES)
        return NULL;

    json_object *o = json_object_new_object();

    if (!o)
        return NULL;

    json_object *rows = json_object_new_array();

    if (!put(o, "processes", rows))
        goto fail;

    json_object *timeline = json_object_new_array();

    if (!put(o, "timeline", timeline))
        goto fail;

    for (int i = 0; i < s->process_count; i++) {
        if (!append(rows, process_json(&s->processes[i])))
            goto fail;
    }

    for (int i = 0; i < r->block_count; i++) {
        if (!append(timeline, block_json(&r->blocks[i])))
            goto fail;
    }

    if (!put(o, "algorithm",
             json_object_new_string(code(s->algorithm))) ||
        !put(o, "total_time",
             json_object_new_int(r->total_time)) ||
        !put(o, "idle_time",
             json_object_new_int(r->idle_time)) ||
        !put(o, "average_waiting",
             json_object_new_double(r->average_waiting)) ||
        !put(o, "average_turnaround",
             json_object_new_double(r->average_turnaround)) ||
        !put(o, "average_response",
             json_object_new_double(r->average_response)) ||
        !put(o, "cpu_utilization",
             json_object_new_double(r->cpu_utilization)))
        goto fail;

    if (s->algorithm == ALGO_PRIORITY) {
        const char *mode = "nonpreemptive";

        if (s->priority_mode == PRIORITY_PREEMPTIVE)
            mode = "preemptive";
        else if (s->priority_mode == PRIORITY_RR)
            mode = "rr";

        if (!put(o, "priority_mode",
                 json_object_new_string(mode)) ||
            !put(o, "aging_interval",
                 json_object_new_int(s->aging_interval)))
            goto fail;

        if (s->priority_mode == PRIORITY_RR &&
            !put(o, "quantum",
                 json_object_new_int(s->quantum)))
            goto fail;
    }

    if (s->algorithm == ALGO_RR &&
        !put(o, "quantum", json_object_new_int(s->quantum)))
        goto fail;

    return o;

fail:
    json_object_put(o);
    return NULL;
}

static json_object *envelope(bool ok)
{
    json_object *o = json_object_new_object();

    if (!o ||
        !put(o, "version",
             json_object_new_int(IPC_PROTOCOL_VERSION)) ||
        !put(o, "ok", json_object_new_boolean(ok))) {

        json_object_put(o);
        return NULL;
    }

    return o;
}

json_object *create_error_response(const char *message)
{
    json_object *o = envelope(false);

    if (!o ||
        !put(o, "error", json_object_new_string(
            message ? message : "Simulation failed."))) {

        json_object_put(o);
        return NULL;
    }

    return o;
}

static json_object *results_json(const Simulation *s,
                                 int count)
{
    if (!s)
        return create_error_response("Missing simulation.");

    json_object *o = envelope(true);

    if (!o)
        return NULL;

    json_object *results = json_object_new_array();

    if (!put(o, "results", results) ||
        !put(o, "mode", json_object_new_string(
            count == 1 ? "single" : "compare")))
        goto fail;

    double best = s[0].result.average_waiting;

    for (int i = 0; i < count; i++) {
        if (!s[i].success) {
            json_object_put(o);

            return create_error_response(
                "Simulation did not finish."
            );
        }

        if (!append(results, result_json(&s[i])))
            goto fail;

        if (s[i].result.average_waiting < best)
            best = s[i].result.average_waiting;
    }

    if (count > 1) {
        json_object *winners = json_object_new_array();

        if (!put(o, "winners", winners) ||
            !put(o, "lowest_average_waiting",
                 json_object_new_double(best)))
            goto fail;

        // Include every algorithm tied for the lowest waiting time.
        for (int i = 0; i < count; i++) {
            if (s[i].result.average_waiting == best &&
                !append(winners, json_object_new_string(
                    code(s[i].algorithm))))
                goto fail;
        }
    }

    return o;

fail:
    json_object_put(o);
    return NULL;
}

json_object *simulation_to_json(const Simulation *s)
{
    return results_json(s, 1);
}

json_object *comparison_to_json(
    const Simulation simulations[])
{
    return results_json(simulations, ALGORITHM_COUNT);
}
