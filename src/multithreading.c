/*
 * multithreading.c - Approach 3: N POSIX threads (shared memory).
 *
 * All threads live in the same process, so they can see the same
 * variables. Each thread counts in a LOCAL variable during the loop and
 * adds it to the shared total only ONCE at the end, under a mutex.
 *   -> N lock operations in total, instead of up to 10^8.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "project.h"
#include "utils.h"

/* Data shared by all threads. */
typedef struct {
    uint64_t        total_inside;  /* final sum             */
    pthread_mutex_t lock;          /* protects total_inside */
} shared_t;

/* Private argument for each thread. */
typedef struct {
    int       id;
    uint64_t  my_points;
    shared_t *shared;
} thread_arg_t;

static void *thread_work(void *p)
{
    thread_arg_t *arg = p;

    unsigned int seed = make_seed((unsigned int)arg->id);   /* own seed    */
    uint64_t local = count_inside(arg->my_points, &seed);   /* local count */

    /* Critical section: one short update per thread. Without the mutex,
     * two threads doing "total += local" at the same time could lose an
     * update (read-modify-write race condition). */
    pthread_mutex_lock(&arg->shared->lock);
    arg->shared->total_inside += local;
    pthread_mutex_unlock(&arg->shared->lock);

    return NULL;
}

int run_multithreading(uint64_t total, int workers, run_result_t *out)
{
    pthread_t    *tids = calloc((size_t)workers, sizeof *tids);
    thread_arg_t *args = calloc((size_t)workers, sizeof *args);
    if (tids == NULL || args == NULL) {
        perror("calloc");
        free(tids);
        free(args);
        return -1;
    }

    shared_t shared;
    shared.total_inside = 0;
    pthread_mutex_init(&shared.lock, NULL);

    int created = 0;
    int failed  = 0;

    double t0 = now_wall();                             /* start timer */

    /* ---- 1. create the threads ---- */
    for (int i = 0; i < workers; i++) {
        /* Each thread gets its OWN args[i]. Passing the address of one
         * loop variable to all threads would be a classic bug. */
        args[i].id        = i;
        args[i].my_points = share_of(total, workers, i);
        args[i].shared    = &shared;

        int rc = pthread_create(&tids[i], NULL, thread_work, &args[i]);
        if (rc != 0) {
            /* pthread functions return the error code instead of setting errno */
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));
            failed = 1;
            break;
        }
        created++;
    }

    /* ---- 2. wait for every created thread ---- */
    for (int i = 0; i < created; i++) {
        int rc = pthread_join(tids[i], NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(rc));
            failed = 1;
        }
    }

    double t1 = now_wall();                             /* stop timer */

    pthread_mutex_destroy(&shared.lock);
    free(tids);
    free(args);

    if (failed)
        return -1;

    out->mode      = "Multithreaded";
    out->workers   = workers;
    out->total     = total;
    out->inside    = shared.total_inside;
    out->pi        = estimate_pi(shared.total_inside, total);
    out->wall_time = t1 - t0;
    return 0;
}