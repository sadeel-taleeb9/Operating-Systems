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
    /* TODO (Task 5.3):
     *   1. Make a LOCAL counter (which integer type? why?).
     *   2. Loop n times:
     *        - make a random x in [0, 1] and a random y in [0, 1]
     *          (which random function is safe when many threads call it?
     *           hint: it takes the seed pointer)
     *        - if the point is inside the quarter circle, add 1 to the counter
     *          (can you do the check without sqrt()?)
     *   3. Return the counter.
     */
    (void)n;
    (void)seed;
    return 0;
}
