/*
 * benchmark.c - runs the approaches, computes speedups, prints tables,
 *               and does the Amdahl's Law measurement.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "project.h"
#include "utils.h"

/* Which approach to run (used by run_repeated). */
typedef enum { APPROACH_SEQ, APPROACH_PROC, APPROACH_THREAD } approach_t;

static int run_once(approach_t a, uint64_t total, int workers, run_result_t *r)
{
    switch (a) {
    case APPROACH_SEQ:    return run_sequential(total, r);
    case APPROACH_PROC:   return run_multiprocessing(total, workers, r);
    case APPROACH_THREAD: return run_multithreading(total, workers, r);
    }
    return -1;
}

/*
 * Run the same configuration `repeat` times and keep the MEDIAN time.
 * The median ignores one-off slow runs (e.g. the OS doing something else).
 * The pi/inside values reported are from the last run.
 */
static int run_repeated(approach_t a, uint64_t total, int workers,
                        int repeat, run_result_t *out)
{
    double *times = malloc((size_t)repeat * sizeof *times);
    if (times == NULL) {
        perror("malloc");
        return -1;
    }

    for (int k = 0; k < repeat; k++) {
        if (run_once(a, total, workers, out) != 0) {
            free(times);
            return -1;
        }
        times[k] = out->wall_time;
    }
    out->wall_time = median(times, repeat);
    free(times);
    return 0;
}

void print_result(const run_result_t *r, double seq_time)
{
    printf("%-15s N=%-3d inside=%-10llu pi=%.8f  |error|=%.8f  time=%.6f s",
           r->mode, r->workers, (unsigned long long)r->inside,
           r->pi, fabs(r->pi - M_PI), r->wall_time);
    if (seq_time > 0.0)
        printf("  speedup=%.3f", seq_time / r->wall_time);
    printf("\n");
}

/* --mode all : sequential + processes + threads, for one value of N. */
int run_all(uint64_t total, int workers, int repeat)
{
    run_result_t seq, proc, thr;

    if (run_repeated(APPROACH_SEQ, total, 1, repeat, &seq) != 0)            return -1;
    print_result(&seq, 0.0);

    if (run_repeated(APPROACH_PROC, total, workers, repeat, &proc) != 0)    return -1;
    print_result(&proc, seq.wall_time);

    if (run_repeated(APPROACH_THREAD, total, workers, repeat, &thr) != 0)   return -1;
    print_result(&thr, seq.wall_time);

    return 0;
}

/* --mode benchmark : the full table from the PDF (N = 2, 4, 8, 16). */
int run_benchmark(uint64_t total, int repeat, const char *csv_path)
{
    const int counts[] = BENCH_WORKER_COUNTS;
    run_result_t rows[1 + 2 * BENCH_WORKER_COUNT_LEN];
    int n = 0;

    printf("Benchmark: %llu points, %d run(s) per configuration (median time), "
           "%ld logical CPUs online\n\n",
           (unsigned long long)total, repeat, online_cpus());

    if (run_repeated(APPROACH_SEQ, total, 1, repeat, &rows[n]) != 0) return -1;
    print_result(&rows[n], 0.0);
    double seq_time = rows[n].wall_time;
    n++;

    for (int i = 0; i < BENCH_WORKER_COUNT_LEN; i++) {
        if (run_repeated(APPROACH_PROC, total, counts[i], repeat, &rows[n]) != 0) return -1;
        print_result(&rows[n], seq_time);
        n++;
    }
    for (int i = 0; i < BENCH_WORKER_COUNT_LEN; i++) {
        if (run_repeated(APPROACH_THREAD, total, counts[i], repeat, &rows[n]) != 0) return -1;
        print_result(&rows[n], seq_time);
        n++;
    }

    /* Summary table in the same layout as the PDF */
    printf("\n================ Performance Summary Table ================\n");
    printf("%-16s %-12s %-22s %-16s\n",
           "Execution Mode", "Workers (N)", "Total Exec. Time (s)", "Speedup (S)");
    printf("-----------------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        if (i == 0)
            printf("%-16s %-12d %-22.6f %-16s\n",
                   rows[i].mode, rows[i].workers, rows[i].wall_time, "1.0 (Baseline)");
        else
            printf("%-16s %-12d %-22.6f %-16.3f\n",
                   rows[i].mode, rows[i].workers, rows[i].wall_time,
                   seq_time / rows[i].wall_time);
    }
    printf("===========================================================\n");

    if (csv_path != NULL) {
        FILE *f = fopen(csv_path, "w");
        if (f == NULL) {
            perror(csv_path);
            return -1;
        }
        fprintf(f, "mode,workers,points,inside,pi,abs_error,time_s,speedup\n");
        for (int i = 0; i < n; i++)
            fprintf(f, "%s,%d,%llu,%llu,%.10f,%.10f,%.6f,%.4f\n",
                    rows[i].mode, rows[i].workers,
                    (unsigned long long)rows[i].total,
                    (unsigned long long)rows[i].inside,
                    rows[i].pi, fabs(rows[i].pi - M_PI),
                    rows[i].wall_time, seq_time / rows[i].wall_time);
        fclose(f);
        printf("CSV saved to %s\n", csv_path);
    }
    return 0;
}

/*
 * --mode amdahl : measure the serial and parallelizable parts of the
 * NAIVE SEQUENTIAL code with time markers, then use P in Amdahl's Law.
 *
 * We do NOT use any measured parallel speedup here (that would be the
 * mistake the PDF warns about).
 */
int run_amdahl(uint64_t total, double program_start_wall, double program_start_cpu)
{
    amdahl_profile_t p;
    run_result_t r;

    if (run_sequential_profiled(total, program_start_wall, program_start_cpu, &p, &r) != 0)
        return -1;

    double serial_cpu  = p.serial_before_cpu + p.serial_after_cpu;
    double total_cpu   = serial_cpu + p.parallel_cpu;
    double serial_wall = p.serial_before_wall + p.serial_after_wall;
    double total_wall  = serial_wall + p.parallel_wall;

    double f_cpu  = serial_cpu / total_cpu;      /* serial fraction (CPU time)  */
    double f_wall = serial_wall / total_wall;    /* serial fraction (wall time) */
    double P      = 1.0 - f_cpu;                 /* parallelizable fraction     */

    printf("\n================ Amdahl's Law: measured sections ================\n");
    printf("%-38s %16s %16s\n", "Section of the naive sequential code", "CPU time (s)", "Wall time (s)");
    printf("%-38s %16.9f %16.9f\n", "Serial: start -> loop start",   p.serial_before_cpu, p.serial_before_wall);
    printf("%-38s %16.9f %16.9f\n", "Parallelizable: Monte Carlo loop", p.parallel_cpu,  p.parallel_wall);
    printf("%-38s %16.9f %16.9f\n", "Serial: loop end -> result printed", p.serial_after_cpu, p.serial_after_wall);
    printf("%-38s %16.9f %16.9f\n", "Total", total_cpu, total_wall);
    printf("-----------------------------------------------------------------\n");
    printf("Serial fraction (1-P) from CPU time  = %.3e  (%.6f %%)\n", f_cpu,  100.0 * f_cpu);
    printf("Serial fraction (1-P) from wall time = %.3e  (%.6f %%)\n", f_wall, 100.0 * f_wall);
    printf("Parallelizable fraction P (CPU time) = %.9f\n", P);

    const int counts[] = BENCH_WORKER_COUNTS;
    long cpus = online_cpus();

    printf("\nTheoretical speedup limit  S(N) = 1 / ((1 - P) + P / N)\n");
    printf("%-6s %-20s %s\n", "N", "S(N) Amdahl", "S(min(N, CPUs)) [extra, see README]");
    for (int i = 0; i < BENCH_WORKER_COUNT_LEN; i++) {
        int N = counts[i];
        double S = 1.0 / ((1.0 - P) + P / N);
        int Neff = (cpus > 0 && N > cpus) ? (int)cpus : N;
        double Seff = 1.0 / ((1.0 - P) + P / Neff);
        printf("%-6d %-20.4f %.4f  (N limited to %d)\n", N, S, Seff, Neff);
    }
    if (f_cpu > 0.0)
        printf("Upper bound as N -> infinity: 1 / (1 - P) = %.1f\n", 1.0 / f_cpu);
    printf("=================================================================\n");
    printf("Note: the startup before main() (loading the program) is not measured.\n");
    return 0;
}
