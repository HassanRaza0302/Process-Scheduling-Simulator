#include <stdio.h>
#include <pthread.h>

#define WORKERS 2
#define TIME_UNITS 10000

static int completed_units = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static void *run_worker(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < TIME_UNITS; i++) {
        pthread_mutex_lock(&lock);
        completed_units++;
        pthread_mutex_unlock(&lock);
    }

    printf("Worker %d finished %d time units.\n",
           id, TIME_UNITS);

    return NULL;
}

int main(void)
{
    pthread_t workers[WORKERS];
    int ids[WORKERS] = {1, 2};

    printf("\nThread synchronization test\n");
    printf("---------------------------\n");

    for (int i = 0; i < WORKERS; i++) {
        if (pthread_create(&workers[i], NULL,
                           run_worker, &ids[i]) != 0) {
            fprintf(stderr, "Could not start worker %d.\n", ids[i]);
            return 1;
        }
    }

    for (int i = 0; i < WORKERS; i++) {
        if (pthread_join(workers[i], NULL) != 0) {
            fprintf(stderr, "Could not join worker %d.\n", ids[i]);
            return 1;
        }
    }

    pthread_mutex_destroy(&lock);

    int expected = WORKERS * TIME_UNITS;

    printf("\nExpected time units: %d\n", expected);
    printf("Completed time units: %d\n", completed_units);

    if (completed_units != expected) {
        printf("Result: Failed\n");
        return 1;
    }

    printf("Result: Passed\n\n");
    return 0;
}
