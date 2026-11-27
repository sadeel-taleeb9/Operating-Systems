/*
 * project.h - main declarations for the Monte Carlo Pi project
 *             (ENCS3390 Operating Systems, Project 1).
 */
#ifndef PROJECT_H
#define PROJECT_H

#include <stdint.h>

/* The PDF requires exactly 10^8 points. --points only exists for quick tests. */
#define DEFAULT_TOTAL_POINTS 100000000ULL

/* Worker counts the report table asks for. */
#define BENCH_WORKER_COUNTS { 2, 4, 8, 16 }
#define BENCH_WORKER_COUNT_LEN 4

#define MAX_WORKERS 1024

/* Result of one run of any approach. */
typedef struct {
    const char *mode;     /* "Sequential", "Multiprocessed", "Multithreaded" */
    int         workers;
    uint64_t    total;    /* points generated              */
    uint64_t    inside;   /* points with x^2 + y^2 <= 1    */
    double      pi;
    double      wall_time; /* seconds                      */
} run_result_t;

/* Timings of the naive sequential program, split into serial and
 * parallelizable sections (see docs/AMDAHL.md). */
typedef struct {
    double serial_before_wall, serial_before_cpu; /* program start -> loop start  */
    double parallel_wall,      parallel_cpu;      /* the Monte Carlo loop          */
    double serial_after_wall,  serial_after_cpu;  /* loop end -> result printed    */
} amdahl_profile_t;

/* ---- monte_carlo.c : the core work, shared by all three approaches ---- */
uint64_t count_inside(uint64_t n, unsigned int *seed);

/* ---- sequential.c ---- */
int run_sequential(uint64_t total, run_result_t *out);
int run_sequential_profiled(uint64_t total,
                            double program_start_wall, double program_start_cpu,
                            amdahl_profile_t *prof, run_result_t *out);

/* ---- multiprocessing.c ---- */
int run_multiprocessing(uint64_t total, int workers, run_result_t *out);

/* ---- multithreading.c ---- */
int run_multithreading(uint64_t total, int workers, run_result_t *out);

/* ---- benchmark.c ---- */
void print_result(const run_result_t *r, double seq_time);
int  run_all(uint64_t total, int workers, int repeat);
int  run_benchmark(uint64_t total, int repeat, const char *csv_path);
int  run_amdahl(uint64_t total, double program_start_wall, double program_start_cpu);

/* All functions above return 0 on success and -1 on failure. */

#endif /* PROJECT_H */
