/*
 * sequential.c - Approach 1: naive sequential (single loop, main thread).
 */
#include <stdio.h>
#include "project.h"
#include "utils.h"

int run_sequential(uint64_t total, run_result_t *out)
{
    double t0 = now_wall();                 /* start timer */

    unsigned int seed = make_seed(0);
    uint64_t inside = count_inside(total, &seed);   /* all 10^8 points, one loop */

    double t1 = now_wall();                 /* stop timer */

    out->mode      = "Sequential";
    out->workers   = 1;
    out->total     = total;
    out->inside    = inside;
    out->pi        = estimate_pi(inside, total);
    out->wall_time = t1 - t0;
    return 0;
}

/*
 * Same naive sequential program, but with time markers around each
 * section, for the Amdahl's Law measurement (see docs/AMDAHL.md).
 *
 * program_start_wall / program_start_cpu were taken at the first line
 * of main(), so the argument parsing is already inside the measurement.
 */
int run_sequential_profiled(uint64_t total,
                            double program_start_wall, double program_start_cpu,
                            amdahl_profile_t *prof, run_result_t *out)
{
    /* --- SERIAL section 1: setup --- */
    unsigned int seed = make_seed(0);
    uint64_t inside = 0;

    double loop_start_wall = now_wall();          /* marker: loop start */
    double loop_start_cpu  = now_cpu();

    /* --- PARALLELIZABLE section: the Monte Carlo loop --- */
    inside = count_inside(total, &seed);

    double loop_end_wall = now_wall();            /* marker: loop end */
    double loop_end_cpu  = now_cpu();

    /* --- SERIAL section 2: combine + output --- */
    double pi = estimate_pi(inside, total);
    printf("Sequential result: inside = %llu / %llu, pi = %.8f\n",
           (unsigned long long)inside, (unsigned long long)total, pi);
    fflush(stdout);

    double end_wall = now_wall();                 /* marker: end */
    double end_cpu  = now_cpu();

    /* durations of the three sections */
    prof->serial_before_wall = loop_start_wall - program_start_wall;
    prof->serial_before_cpu  = loop_start_cpu  - program_start_cpu;
    prof->parallel_wall      = loop_end_wall   - loop_start_wall;
    prof->parallel_cpu       = loop_end_cpu    - loop_start_cpu;
    prof->serial_after_wall  = end_wall        - loop_end_wall;
    prof->serial_after_cpu   = end_cpu         - loop_end_cpu;

    out->mode      = "Sequential";
    out->workers   = 1;
    out->total     = total;
    out->inside    = inside;
    out->pi        = pi;
    out->wall_time = end_wall - program_start_wall;
    return 0;
}