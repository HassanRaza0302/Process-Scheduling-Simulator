#include "ipc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int passed = 0;

static void test_algorithms(void)
{
    const char *names[] = {
        "FCFS", "SJF", "SRTN",
        "Priority", "RR", "MLFQ"
    };

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        char message[512];
        char error[256];

        SimulationRequest request = {0};

        snprintf(message, sizeof(message),
            "{\"version\":1,"
            "\"mode\":\"single\","
            "\"algorithm\":\"%s\","
            "\"quantum\":2,"
            "\"processes\":["
            "{\"pid\":1,\"arrival\":0,"
            "\"burst\":5,\"priority\":2}]}",
            names[i]);

        assert(parse_request(message, &request,
                             error, sizeof(error)));

        assert(request.mode == MODE_SINGLE);
        assert(request.algorithm == (Algorithm)i);
        assert(request.process_count == 1);
        assert(request.quantum == 2);

        assert(request.processes[0].pid == 1);
        assert(request.processes[0].arrival_time == 0);
        assert(request.processes[0].burst_time == 5);
        assert(request.processes[0].priority == 2);
        assert(request.processes[0].remaining_time == 5);

        printf("[PASS] %s request\n", names[i]);
        passed++;
    }
}

static void test_comparison(void)
{
    const char *message =
        "{\"version\":1,"
        "\"mode\":\"compare\","
        "\"quantum\":3,"
        "\"processes\":["
        "{\"pid\":1,\"arrival\":0,"
        "\"burst\":5,\"priority\":2},"
        "{\"pid\":2,\"arrival\":1,"
        "\"burst\":3,\"priority\":1}]}";

    SimulationRequest request = {0};
    char error[256];

    assert(parse_request(message, &request,
                         error, sizeof(error)));

    assert(request.mode == MODE_COMPARE);
    assert(request.process_count == 2);
    assert(request.quantum == 3);
    assert(request.processes[1].pid == 2);

    printf("[PASS] Comparison mode request\n");
    passed++;
}

static void test_default_quantum(void)
{
    const char *message =
        "{\"version\":1,"
        "\"mode\":\"single\","
        "\"algorithm\":\"RR\","
        "\"processes\":["
        "{\"pid\":1,\"arrival\":0,"
        "\"burst\":5,\"priority\":1}]}";

    SimulationRequest request = {0};
    char error[256];

    assert(parse_request(message, &request,
                         error, sizeof(error)));

    assert(request.quantum == 2);

    printf("[PASS] Default time quantum\n");
    passed++;
}

static void expect_rejection(const char *name,
                             const char *message)
{
    SimulationRequest request = {0};
    char error[256] = {0};

    bool accepted = parse_request(message, &request,
                                  error, sizeof(error));

    assert(!accepted);
    assert(strlen(error) > 0);

    printf("[PASS] %s\n", name);
    passed++;
}

static void test_invalid_requests(void)
{
    expect_rejection(
        "Malformed JSON rejected",
        "{invalid json}"
    );

    expect_rejection(
        "Unknown algorithm rejected",
        "{\"version\":1,\"mode\":\"single\","
        "\"algorithm\":\"UNKNOWN\","
        "\"processes\":[{\"pid\":1,\"arrival\":0,"
        "\"burst\":5,\"priority\":1}]}"
    );

    expect_rejection(
        "Invalid protocol version rejected",
        "{\"version\":99,\"mode\":\"compare\","
        "\"processes\":[{\"pid\":1,\"arrival\":0,"
        "\"burst\":5,\"priority\":1}]}"
    );

    expect_rejection(
        "Empty process list rejected",
        "{\"version\":1,\"mode\":\"compare\","
        "\"processes\":[]}"
    );

    expect_rejection(
        "Duplicate PID rejected",
        "{\"version\":1,\"mode\":\"compare\","
        "\"processes\":["
        "{\"pid\":1,\"arrival\":0,\"burst\":5,\"priority\":1},"
        "{\"pid\":1,\"arrival\":1,\"burst\":2,\"priority\":2}]}"
    );

    expect_rejection(
        "Negative burst time rejected",
        "{\"version\":1,\"mode\":\"compare\","
        "\"processes\":["
        "{\"pid\":1,\"arrival\":0,\"burst\":-5,\"priority\":1}]}"
    );

    expect_rejection(
        "Invalid quantum rejected",
        "{\"version\":1,\"mode\":\"single\","
        "\"algorithm\":\"RR\",\"quantum\":0,"
        "\"processes\":["
        "{\"pid\":1,\"arrival\":0,\"burst\":5,\"priority\":1}]}"
    );

    expect_rejection(
        "Missing process information rejected",
        "{\"version\":1,\"mode\":\"compare\","
        "\"processes\":[{\"pid\":1}]}"
    );
}

int main(void)
{
    printf("\nJSON request parser tests\n");
    printf("-------------------------\n");

    test_algorithms();
    test_comparison();
    test_default_quantum();
    test_invalid_requests();

    assert(passed == 16);

    printf("\nAll %d JSON request tests passed.\n\n",
           passed);

    return 0;
}
