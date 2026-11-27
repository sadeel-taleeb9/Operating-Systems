/*
 * multiprocessing.c - Approach 2: N worker processes + pipes.
 *
 * Each child has its OWN copy of memory (separate address space), so it
 * cannot just write into a variable of the parent. It sends its local
 * count back through a pipe instead (IPC).
 *
 *   parent ──fork──> child 0 ──pipe 0──┐
 *          ──fork──> child 1 ──pipe 1──┤──> parent reads & sums
 *          ...                         │
 *          ──fork──> child N-1 ─pipe N-1┘
 *
 * Useful helpers already in utils.c: share_of(), make_seed(),
 * write_all(), read_all(), estimate_pi(), now_wall().
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "project.h"
#include "utils.h"

int run_multiprocessing(uint64_t total, int workers, run_result_t *out)
{
    /* TODO (Phase 6):
     *
     * Preparation
     *   - Allocate an array for the children's pids and an array for the
     *     pipes' read ends (one per worker). Check the allocation.
     *   - fflush(stdout) before forking. Why?
     *   - Start the timer.
     *
     * 1. Create the workers (loop i = 0 .. workers-1)
     *   - pipe(fd)   -> fd[0] = read end, fd[1] = write end. Check errors.
     *   - pid = fork(). Check errors.
     *   - CHILD (pid == 0):
     *       * close fd[0] and every read end inherited from earlier pipes
     *       * free the two arrays (the child got a copy it does not need)
     *       * own seed: make_seed(i)
     *       * count its share: share_of(total, workers, i)
     *       * write the count into fd[1] (write_all), close fd[1]
     *       * _exit(0) on success, _exit(1) on failure   (why not exit()?)
     *   - PARENT:
     *       * close fd[1]   (what breaks if you forget this?)
     *       * save the pid and fd[0]
     *
     *   If pipe/fork fails half-way: kill() the children already created.
     *
     * 2. Read the results
     *   - For each child: read_all() one uint64_t from its read end,
     *     check that the full size arrived, add it to the total, close it.
     *
     * 3. Wait for every child (no zombies)
     *   - waitpid() each pid (retry if errno == EINTR).
     *   - Check WIFEXITED(status) and WEXITSTATUS(status) == 0.
     *
     * 4. Finish
     *   - Stop the timer, free the arrays.
     *   - On any failure return -1.
     *   - Fill *out: mode = "Multiprocessed", workers, total, inside,
     *     pi, wall_time. Return 0.
     */
    (void)total;
    (void)workers;
    (void)out;
    fprintf(stderr, "TODO: run_multiprocessing() is not implemented yet\n");
    return -1;
}
