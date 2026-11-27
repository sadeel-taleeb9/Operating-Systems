/*
 * utils.h - small helpers shared by every part of the program:
 *           clocks, seeds, workload splitting, safe pipe I/O, parsing.
 */
#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

/* ---------- time ---------- */

/* Wall-clock time in seconds (CLOCK_MONOTONIC: never jumps backwards). */
double now_wall(void);

/* CPU time used by the whole process so far, in seconds
 * (CLOCK_PROCESS_CPUTIME_ID). Used for the Amdahl measurement. */
double now_cpu(void);

/* ---------- random seeds ---------- */

/* Use a fixed base seed instead of time + pid (for reproducible tests). */
void set_fixed_seed(uint64_t base);

/* Returns a different seed for every worker.
 * Normal mode : mixes current time (ns) + process id + worker id.
 * Fixed mode  : mixes the fixed base seed + worker id only.            */
unsigned int make_seed(unsigned int worker_id);

/* ---------- workload ---------- */

/* How many points worker `id` (0..workers-1) must generate.
 * If total is not divisible by workers, the first (total % workers)
 * workers get one extra point, so the shares always add up to total. */
uint64_t share_of(uint64_t total, int workers, int id);

/* pi = 4 * inside / total */
double estimate_pi(uint64_t inside, uint64_t total);

/* ---------- pipe I/O ---------- */

/* write()/read() may transfer fewer bytes than asked or be interrupted
 * by a signal. These loop until all n bytes are done.
 * Return n on success, or a smaller value on error / EOF.             */
ssize_t write_all(int fd, const void *buf, size_t n);
ssize_t read_all(int fd, void *buf, size_t n);

/* ---------- misc ---------- */

/* Strict string -> number conversion. Returns 0 on success, -1 on bad input. */
int parse_u64(const char *s, uint64_t *out);
int parse_int(const char *s, int *out);

/* Median of n values (sorts the array in place). */
double median(double *v, int n);

/* Number of logical CPUs currently online. */
long online_cpus(void);

#endif /* UTILS_H */
