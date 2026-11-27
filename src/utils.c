/*
 * utils.c - helper functions (timing, seeds, workload split, pipe I/O).
 */
#include "utils.h"

#include <errno.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* Time                                                                */
/* ------------------------------------------------------------------ */

/* We use clock_gettime() instead of time(): time() only has 1-second
 * resolution, which is useless for runs that take ~0.3 s.           */
double now_wall(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

double now_cpu(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* ------------------------------------------------------------------ */
/* Seeds                                                               */
/* ------------------------------------------------------------------ */

static int      use_fixed_seed = 0;
static uint64_t fixed_seed_base = 0;

void set_fixed_seed(uint64_t base)
{
    use_fixed_seed = 1;
    fixed_seed_base = base;
}

/* "splitmix64" finalizer: scrambles the bits so that close inputs
 * (e.g. worker 1 and worker 2) give completely different seeds. */
static uint64_t mix64(uint64_t x)
{
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ULL;
    x ^= x >> 27; x *= 0x94D049BB133111EBULL;
    x ^= x >> 31;
    return x;
}

unsigned int make_seed(unsigned int worker_id)
{
    uint64_t x;

    if (use_fixed_seed) {
        x = fixed_seed_base;          /* --seed given: reproducible results */
    } else {
        /* Time + process id, as the PDF suggests. */
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        x = (uint64_t)ts.tv_sec * 1000000007ULL ^ (uint64_t)ts.tv_nsec;
        x ^= (uint64_t)getpid() << 20;
    }

    /* Worker id is always mixed in. Threads share one pid, so this is
     * what keeps their seeds different from each other. */
    x ^= ((uint64_t)worker_id + 1) * 0x9E3779B97F4A7C15ULL;
    x = mix64(x);

    return (unsigned int)(x ^ (x >> 32));
}

/* ------------------------------------------------------------------ */
/* Workload                                                            */
/* ------------------------------------------------------------------ */

uint64_t share_of(uint64_t total, int workers, int id)
{
    uint64_t base = total / (uint64_t)workers;   /* equal part for everyone      */
    uint64_t rem  = total % (uint64_t)workers;   /* points left after dividing   */
    return base + ((uint64_t)id < rem ? 1 : 0);  /* first `rem` workers get +1   */
}

double estimate_pi(uint64_t inside, uint64_t total)
{
    return 4.0 * (double)inside / (double)total;
}

/* ------------------------------------------------------------------ */
/* Pipe I/O                                                            */
/* ------------------------------------------------------------------ */

ssize_t write_all(int fd, const void *buf, size_t n)
{
    const char *p = buf;
    size_t done = 0;

    while (done < n) {
        ssize_t w = write(fd, p + done, n - done);
        if (w < 0) {
            if (errno == EINTR) continue;   /* interrupted by a signal: retry */
            return (ssize_t)done;
        }
        done += (size_t)w;
    }
    return (ssize_t)done;
}

ssize_t read_all(int fd, void *buf, size_t n)
{
    char *p = buf;
    size_t done = 0;

    while (done < n) {
        ssize_t r = read(fd, p + done, n - done);
        if (r < 0) {
            if (errno == EINTR) continue;
            return (ssize_t)done;
        }
        if (r == 0)          /* EOF: writer closed the pipe before sending everything */
            break;
        done += (size_t)r;
    }
    return (ssize_t)done;
}

/* ------------------------------------------------------------------ */
/* Misc                                                                */
/* ------------------------------------------------------------------ */

int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    if (s == NULL || *s == '\0' || *s == '-')
        return -1;
    errno = 0;
    unsigned long long v = strtoull(s, &end, 10);
    if (errno != 0 || *end != '\0')
        return -1;
    *out = (uint64_t)v;
    return 0;
}

int parse_int(const char *s, int *out)
{
    char *end;
    if (s == NULL || *s == '\0')
        return -1;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno != 0 || *end != '\0' || v < -2147483647L || v > 2147483647L)
        return -1;
    *out = (int)v;
    return 0;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

double median(double *v, int n)
{
    qsort(v, (size_t)n, sizeof v[0], cmp_double);
    if (n % 2 == 1)
        return v[n / 2];
    return (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

long online_cpus(void)
{
    return sysconf(_SC_NPROCESSORS_ONLN);
}
