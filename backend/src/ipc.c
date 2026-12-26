#include "ipc.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static bool send_all(int fd, const char *data, size_t length)
{
    size_t sent = 0;

    while (sent < length) {
        ssize_t bytes = send(
            fd,
            data + sent,
            length - sent,
            MSG_NOSIGNAL
        );

        if (bytes < 0) {
            if (errno == EINTR)
                continue;

            return false;
        }

        if (bytes == 0)
            return false;

        sent += (size_t)bytes;
    }

    return true;
}

bool send_json_response(int socket_fd,
                        json_object *response)
{
    if (socket_fd < 0 || response == NULL)
        return false;

    const char *text = json_object_to_json_string_ext(
        response,
        JSON_C_TO_STRING_PLAIN
    );

    if (text == NULL)
        return false;

    if (!send_all(socket_fd, text, strlen(text)))
        return false;

    return send_all(socket_fd, "\n", 1);
}

bool receive_request(int socket_fd,
                     char *buffer,
                     size_t capacity)
{
    if (socket_fd < 0 || buffer == NULL || capacity < 2)
        return false;

    size_t received = 0;
    char chunk[4096];

    while (received < capacity) {
        ssize_t bytes = recv(
            socket_fd,
            chunk,
            sizeof(chunk),
            0
        );

        if (bytes < 0) {
            if (errno == EINTR)
                continue;

            return false;
        }

        if (bytes == 0)
            return false;

        for (ssize_t i = 0; i < bytes; i++) {
            if (chunk[i] == '\n') {
                buffer[received] = '\0';
                return received > 0;
            }

            if (chunk[i] == '\0' ||
                received >= capacity - 1)
                return false;

            buffer[received++] = chunk[i];
        }
    }

    return false;
}

static json_object *execute_single(
    const SimulationRequest *request)
{
    Simulation simulation = {0};

    simulation.algorithm = request->algorithm;
    simulation.process_count = request->process_count;
    simulation.quantum = request->quantum;
    simulation.priority_mode = request->priority_mode;
    simulation.aging_interval = request->aging_interval;

    memcpy(simulation.processes,
           request->processes,
           (size_t)request->process_count * sizeof(Process));

    if (!run_simulation(&simulation))
        return create_error_response(
            "Could not execute the selected algorithm."
        );

    json_object *response =
        simulation_to_json(&simulation);

    schedule_free(&simulation.result);

    return response;
}

static json_object *execute_comparison(
    const SimulationRequest *request)
{
    Simulation simulations[ALGORITHM_COUNT] = {0};

    if (!compare_with_priority(
                            request->priority_mode,
                            request->aging_interval,
                            request->processes,
                            request->process_count,
                            request->quantum,
                            simulations)) {
        return create_error_response(
            "Could not complete the algorithm comparison."
        );
    }

    json_object *response =
        comparison_to_json(simulations);

    free_simulations(simulations);

    return response;
}

int handle_client(int socket_fd)
{
    char *buffer = malloc(MAX_REQUEST_SIZE + 1);

    if (buffer == NULL)
        return 1;

    SimulationRequest request = {0};
    char error[256] = {0};

    json_object *response = NULL;

    if (!receive_request(socket_fd, buffer,
                         MAX_REQUEST_SIZE + 1)) {
        response = create_error_response(
            "Invalid or incomplete request."
        );
    } else if (!parse_request(buffer, &request,
                              error, sizeof(error))) {
        response = create_error_response(error);
    } else if (request.mode == MODE_SINGLE) {
        response = execute_single(&request);
    } else {
        response = execute_comparison(&request);
    }

    free(buffer);

    if (response == NULL) {
        response = create_error_response(
            "Could not prepare the simulation results."
        );
    }

    if (response == NULL)
        return 1;

    bool sent = send_json_response(socket_fd, response);

    json_object_put(response);

    return sent ? 0 : 1;
}
