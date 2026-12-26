#include "mlfq.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

typedef struct {
    int pid;
    int arrival;
    int burst;
} Job;

static void check(const char *name, const Job jobs[], int n,
                  const GanttBlock expected[], int blocks)
{
    Process p[MAX_PROCESSES];
    ScheduleResult r;

    printf("Testing %s... ", name);
    fflush(stdout);

    for (int i = 0; i < n; i++) {
        assert(process_init(&p[i], jobs[i].pid,
                            jobs[i].arrival,
                            jobs[i].burst, 1));
    }

    assert(schedule_init(&r));
    assert(run_mlfq(p, n, &r));
    assert(r.block_count == blocks);

    int idle = 0;

    for (int k = 0; k < blocks; k++) {
        GanttBlock a = r.blocks[k];
        GanttBlock e = expected[k];

        if (a.pid != e.pid ||
            a.start != e.start ||
            a.end != e.end ||
            a.queue_level != e.queue_level) {

            fprintf(stderr,
                    "\nBlock %d: expected P%d [%d,%d) Q%d, "
                    "got P%d [%d,%d) Q%d\n",
                    k, e.pid, e.start, e.end, e.queue_level,
                    a.pid, a.start, a.end, a.queue_level);

            assert(0);
        }

        if (e.pid == IDLE_PID)
            idle += e.end - e.start;
    }

    double wt = 0;
    double tat = 0;
    double rt = 0;

    for (int i = 0; i < n; i++) {
        int first = -1;
        int last = -1;
        int used = 0;

        for (int k = 0; k < blocks; k++) {
            if (expected[k].pid != jobs[i].pid)
                continue;

            if (first < 0)
                first = expected[k].start;

            last = expected[k].end;
            used += expected[k].end - expected[k].start;
        }

        int turn = last - jobs[i].arrival;

        assert(first >= jobs[i].arrival);
        assert(used == jobs[i].burst);
        assert(p[i].state == TERMINATED);
        assert(p[i].remaining_time == 0);
        assert(p[i].start_time == first);
        assert(p[i].completion_time == last);
        assert(p[i].turnaround_time == turn);
        assert(p[i].waiting_time == turn - used);
        assert(p[i].response_time == first - jobs[i].arrival);

        wt += turn - used;
        tat += turn;
        rt += first - jobs[i].arrival;
    }

    int end = expected[blocks - 1].end;

    assert(r.total_time == end);
    assert(r.idle_time == idle);

    assert(fabs(r.average_waiting - wt / n) < 0.001);
    assert(fabs(r.average_turnaround - tat / n) < 0.001);
    assert(fabs(r.average_response - rt / n) < 0.001);

    assert(fabs(r.cpu_utilization -
                100.0 * (end - idle) / end) < 0.001);

    schedule_free(&r);
    puts("passed");
}

int main(void)
{
    // Jobs contain PID, arrival time and burst time.
    // Blocks contain PID, start time, end time and queue level.

    check("original workload",
          (Job[]){
              {1, 0, 5},
              {2, 1, 2},
              {3, 2, 1}
          }, 3,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {2, 2, 4, 0},
              {3, 4, 5, 0},
              {1, 5, 8, 1}
          }, 4);

    check("demotion and Q2 renewal",
          (Job[]){
              {1, 0, 15}
          }, 1,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {1, 2, 6, 1},
              {1, 6, 14, 2},
              {1, 14, 15, 2}
          }, 4);

    check("Q1 interruption",
          (Job[]){
              {1, 0, 9},
              {2, 3, 1}
          }, 2,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {1, 2, 3, 1},
              {2, 3, 4, 0},
              {1, 4, 7, 1},
              {1, 7, 10, 2}
          }, 5);

    check("Q2 interruption",
          (Job[]){
              {1, 0, 15},
              {2, 7, 1}
          }, 2,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {1, 2, 6, 1},
              {1, 6, 7, 2},
              {2, 7, 8, 0},
              {1, 8, 15, 2},
              {1, 15, 16, 2}
          }, 6);

    check("idle gaps",
          (Job[]){
              {2, 6, 1},
              {1, 2, 2}
          }, 2,
          (GanttBlock[]){
              {0, 0, 2, -1},
              {1, 2, 4, 0},
              {0, 4, 6, -1},
              {2, 6, 7, 0}
          }, 4);

    check("rotation at Q2",
          (Job[]){
              {1, 0, 15},
              {2, 0, 15}
          }, 2,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {2, 2, 4, 0},
              {1, 4, 8, 1},
              {2, 8, 12, 1},
              {1, 12, 20, 2},
              {2, 20, 28, 2},
              {1, 28, 29, 2},
              {2, 29, 30, 2}
          }, 8);

    // Check the aging threshold immediately before
    // and exactly when a promotion becomes due.
    for (int wait = 9; wait <= 10; wait++) {
        int start = 2 + wait;

        check(wait == 9 ? "no promotion at 9" :
                          "Q1 to Q0 at 10",
              (Job[]){
                  {1, 0, 4},
                  {2, 0, 2},
                  {3, 0, 2},
                  {4, 0, 2},
                  {5, 0, 2},
                  {6, 0, wait - 8}
              }, 6,
              (GanttBlock[]){
                  {1, 0, 2, 0},
                  {2, 2, 4, 0},
                  {3, 4, 6, 0},
                  {4, 6, 8, 0},
                  {5, 8, 10, 0},
                  {6, 10, start, 0},
                  {1, start, start + 2, wait == 9 ? 1 : 0}
              }, 7);
    }

    check("Q2 to Q1 at 10",
          (Job[]){
              {1, 0, 9},
              {2, 6, 2},
              {3, 6, 2},
              {4, 6, 2},
              {5, 6, 2},
              {6, 6, 2}
          }, 6,
          (GanttBlock[]){
              {1, 0, 2, 0},
              {1, 2, 6, 1},
              {2, 6, 8, 0},
              {3, 8, 10, 0},
              {4, 10, 12, 0},
              {5, 12, 14, 0},
              {6, 14, 16, 0},
              {1, 16, 19, 1}
          }, 8);

    Process p[2];
    ScheduleResult r;

    assert(schedule_init(&r));
    assert(process_init(&p[0], 1, 0, 3, 1));
    assert(process_init(&p[1], 1, 1, 2, 1));

    assert(!run_mlfq(p, 2, &r));
    assert(!run_mlfq(NULL, 0, &r));

    schedule_free(&r);

    puts("Testing invalid input... passed");
    puts("All 10 MLFQ tests passed.");

    return 0;
}
