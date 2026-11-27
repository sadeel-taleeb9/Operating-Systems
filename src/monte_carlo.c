/*
 * monte_carlo.c - the actual computation.
 *
 * All three approaches call this same function, so the comparison is
 * fair: the only difference between them is HOW the work is split.
 */
#include <stdlib.h>
#include "project.h"

/*
 * Generate n random points (x, y) in the unit square [0,1] x [0,1]
 * and return how many fall inside the quarter circle.
 *
 * `seed` points to a variable owned by the caller (one per worker).
 */
uint64_t count_inside(uint64_t n, unsigned int *seed)
{
    uint64_t inside = 0;   /* local counter: no shared variable inside the loop */

    for (uint64_t i = 0; i < n; i++) {
        double x = (double)rand_r(seed) / RAND_MAX;   /* random x in [0, 1] */
        double y = (double)rand_r(seed) / RAND_MAX;   /* random y in [0, 1] */

        if (x * x + y * y <= 1.0)   /* inside the quarter circle? (no sqrt needed) */
            inside++;
    }
    return inside;
}
