/*
 * multiprocessing.c - Approach 2: N worker processes + pipes.
 *
 * Each child has its OWN copy of memory (separate address space), so it
 * cannot just write into a variable of the parent. It sends its local
 * count back through a pipe instead (IPC).
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "project.h"
#include "utils.h"

/* waitpid() that retries if a signal interrupts it. */
static pid_t wait_child(pid_t pid, int *status)
{
    pid_t r;
    do {
        r = waitpid(pid, status, 0);
    } while (r == -1 && errno == EINTR);
    return r;
}

/* Code that runs ONLY in the child process. Never returns. */
static void child_work(int id, uint64_t my_points, int write_fd)
{
    unsigned int seed = make_seed((unsigned int)id);   /* own seed */
    uint64_t inside = count_inside(my_points, &seed);  /* local count */

    int ok = write_all(write_fd, &inside, sizeof inside) == (ssize_t)sizeof inside;
    close(write_fd);

    /* _exit, not exit: the child must not flush the parent's copied
     * stdio buffers or run the parent's atexit handlers. */
    _exit(ok ? 0 : 1);
}

int run_multiprocessing(uint64_t total, int workers, run_result_t *out)
{
    pid_t *pids    = calloc((size_t)workers, sizeof *pids);
    int   *read_fd = calloc((size_t)workers, sizeof *read_fd);
    if (pids == NULL || read_fd == NULL) {
        perror("calloc");
        free(pids);
        free(read_fd);
        return -1;
    }

    fflush(stdout);   /* nothing buffered gets duplicated into children */

    int created = 0;
    int failed  = 0;
    uint64_t total_inside = 0;

    double t0 = now_wall();                             /* start timer */

    /* ---- 1. create one pipe + one child per worker ---- */
    for (int i = 0; i < workers; i++) {
        int fd[2];                       /* fd[0] = read end, fd[1] = write end */
        if (pipe(fd) == -1) {
            perror("pipe");
            failed = 1;
            break;
        }

        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            close(fd[0]);
            close(fd[1]);
            failed = 1;
            break;
        }

        if (pid == 0) {
            /* CHILD: close every read end it inherited (they belong to the parent) */
            close(fd[0]);
            for (int j = 0; j < created; j++)
                close(read_fd[j]);
            /* The child got a copy of these arrays but does not need them. */
            free(pids);
            free(read_fd);
            child_work(i, share_of(total, workers, i), fd[1]);
        }

        /* PARENT: keep the read end, close the write end.
         * If the parent kept the write end open, read() would never
         * see EOF when a child dies without writing. */
        close(fd[1]);
        pids[i]    = pid;
        read_fd[i] = fd[0];
        created++;
    }

    /* If creation failed half-way, stop the children we already started. */
    if (failed) {
        for (int i = 0; i < created; i++)
            kill(pids[i], SIGTERM);
    }

    /* ---- 2. read each child's local count from its pipe ---- */
    for (int i = 0; i < created; i++) {
        uint64_t local = 0;
        if (!failed) {
            ssize_t r = read_all(read_fd[i], &local, sizeof local);
            if (r != (ssize_t)sizeof local) {
                fprintf(stderr, "worker %d: incomplete result from pipe\n", i);
                failed = 1;
            } else {
                total_inside += local;
            }
        }
        close(read_fd[i]);
    }

    /* ---- 3. wait for every child (prevents zombie processes) ---- */
    for (int i = 0; i < created; i++) {
        int status;
        if (wait_child(pids[i], &status) == -1) {
            perror("waitpid");
            failed = 1;
        } else if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "worker %d (pid %d) did not exit normally\n",
                    i, (int)pids[i]);
            failed = 1;
        }
    }

    double t1 = now_wall();                             /* stop timer */

    free(pids);
    free(read_fd);

    if (failed)
        return -1;

    out->mode      = "Multiprocessed";
    out->workers   = workers;
    out->total     = total;
    out->inside    = total_inside;
    out->pi        = estimate_pi(total_inside, total);
    out->wall_time = t1 - t0;
    return 0;
}