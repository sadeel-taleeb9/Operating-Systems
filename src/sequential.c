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
    /* TODO (Tasks 10.3 - 10.4):
     *   1. Decide: which lines are SERIAL and which are PARALLELIZABLE?
     *   2. SERIAL section 1 (setup): make the seed, initialize the counter.
     *   3. Marker: read now_wall() AND now_cpu()   <- loop start
     *   4. PARALLELIZABLE section: the Monte Carlo loop (count_inside).
     *   5. Marker: read now_wall() AND now_cpu()   <- loop end
     *   6. SERIAL section 2: compute pi and printf the result
     *      (then fflush(stdout) so the printing really happens here).
     *   7. Marker: read now_wall() AND now_cpu()   <- end
     *   8. Fill *prof with the three durations (wall and cpu):
     *        serial_before = loop start - program start
     *        parallel      = loop end   - loop start
     *        serial_after  = end        - loop end
     *   9. Fill *out like in run_sequential(); return 0.
     *
     *   NEVER use a measured parallel speedup here.
     */
    (void)total;
    (void)program_start_wall;
    (void)program_start_cpu;
    (void)prof;
    (void)out;
    fprintf(stderr, "TODO: run_sequential_profiled() is not implemented yet\n");
    return -1;
}
