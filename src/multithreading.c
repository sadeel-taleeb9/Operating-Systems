/*
 * multithreading.c - Approach 3: N POSIX threads (shared memory).
 *
 * All threads live in the same process, so they can see the same
 * variables. Each thread should count in a LOCAL variable during the
 * loop and combine its result with the others safely at the end.
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "project.h"
#include "utils.h"

/* TODO (Task 7.2): define your types here, for example:
 *
 *   - a struct for the data SHARED by all threads
 *       (the final total + a pthread_mutex_t that protects it)
 *
 *   - a struct with each thread's PRIVATE argument
 *       (its id, its number of points, a pointer to the shared struct)
 */

/* TODO (Task 7.3): write the thread function
 *
 *   static void *thread_work(void *p)
 *   {
 *       - cast p back to your argument struct
 *       - own seed: make_seed(id)
 *       - local count: count_inside(...)
 *       - lock the mutex, add the local count to the shared total, unlock
 *         (once per thread, NOT once per point. Why?)
 *       - return NULL
 *   }
 */

int run_multithreading(uint64_t total, int workers, run_result_t *out)
{
    /* TODO (Phase 7):
     *   1. Allocate an array of pthread_t and an array of arguments
     *      (one argument struct PER thread; why not one shared variable?).
     *   2. Initialize the shared struct (total = 0, pthread_mutex_init).
     *   3. Start the timer.
     *   4. pthread_create() each thread with its own &args[i].
     *      Note: pthread functions RETURN the error code (use strerror(rc)).
     *   5. pthread_join() every thread that was created.
     *   6. Stop the timer.
     *   7. pthread_mutex_destroy(), free the arrays.
     *   8. Fill *out: mode = "Multithreaded", workers, total, inside,
     *      pi, wall_time. Return 0 (or -1 on any failure).
     */
    (void)total;
    (void)workers;
    (void)out;
    fprintf(stderr, "TODO: run_multithreading() is not implemented yet\n");
    return -1;
}
