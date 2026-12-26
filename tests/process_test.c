#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "process.h"

int main(void)
{
    Process p;

    printf("\nProcess management tests\n");
    printf("------------------------\n");

    assert(process_init(&p, 1, 0, 5, 2));
    printf("[PASS] Valid process creation\n");

    assert(p.pid == 1);
    assert(p.arrival_time == 0);
    assert(p.burst_time == 5);
    assert(p.priority == 2);
    printf("[PASS] Process information\n");

    assert(p.remaining_time == 5);
    assert(p.start_time == -1);
    assert(p.completion_time == -1);
    assert(p.response_time == -1);
    assert(!p.has_started);
    printf("[PASS] Initial execution values\n");

    assert(p.state == NEW);
    assert(strcmp(process_state_name(p.state), "New") == 0);
    printf("[PASS] Initial process state\n");

    assert(!process_init(&p, 0, 0, 5, 1));
    printf("[PASS] Invalid PID rejected\n");

    assert(!process_init(&p, 1, -2, 5, 1));
    printf("[PASS] Negative arrival time rejected\n");

    assert(!process_init(&p, 1, 0, 0, 1));
    printf("[PASS] Zero burst time rejected\n");

    assert(!process_init(&p, 1, 0, -5, 1));
    printf("[PASS] Negative burst time rejected\n");

    assert(!process_init(&p, 1, 0, 5, -1));
    printf("[PASS] Negative priority rejected\n");

    assert(!process_init(NULL, 1, 0, 5, 1));
    printf("[PASS] Null pointer rejected\n");

    assert(process_init(&p, 2, 3, 8, 0));
    assert(p.state == NEW);
    assert(p.remaining_time == 8);
    printf("[PASS] Future arrival and zero priority\n");

    printf("\nAll 11 tests passed.\n\n");

    return 0;
}
