#ifndef IPC_H
#define IPC_H

#include "simulation.h"
#include <json-c/json.h>
#include <stddef.h>

#define MAX_REQUEST_SIZE (64 * 1024)
#define IPC_PROTOCOL_VERSION 1

typedef enum {
    MODE_SINGLE,
    MODE_COMPARE
} SimulationMode;

typedef struct {
    SimulationMode mode;
    Algorithm algorithm;
    Process processes[MAX_PROCESSES];
    int process_count;
    int quantum;
    PriorityMode priority_mode;
    int aging_interval;
} SimulationRequest;

bool parse_request(const char *message,
                   SimulationRequest *request,
                   char *error,
                   size_t error_size);

struct json_object *simulation_to_json(
    const Simulation *simulation
);

struct json_object *comparison_to_json(
    const Simulation simulations[]
);

struct json_object *create_error_response(
    const char *message
);

bool send_json_response(
    int socket_fd,
    struct json_object *response
);

bool receive_request(
    int socket_fd,
    char *buffer,
    size_t capacity
);

int handle_client(int socket_fd);

#endif
