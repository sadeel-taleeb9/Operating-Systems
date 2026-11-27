# My Answers

## Phase 0

### 0.7 Why at least 4 cores? What happens on 2 cores?

The project needs at least 4 cores because speedup only comes from parallelism: workers running at the same moment on different cores. On a 2-core machine, at most 2 workers can run at once. With N = 4, 8 or 16, the extra workers only take turns on the same 2 cores (concurrency, slide 4.11), and switching between them adds context-switch overhead (slide 3.17). So the speedup would stop at about 2 and could even drop slightly as N grows. With 4 or more cores, we can actually observe how speedup changes as N increases.
## Phase 1

### 1.3 Derivation
- Square area = 1 × 1 = 1
- Quarter-circle area = π·1²/4 = π/4
- Points are uniform, so inside/total ≈ (π/4)/1  →  **π ≈ 4 × inside / total**

### 1.4 Estimate with 1000 points, 790 inside
π ≈ 4 × 790 / 1000 = **3.16**. It is close to 3.14159 but not accurate, because 1000 points are too few.

### 1.5 Why x² + y² ≤ 1 instead of sqrt(x² + y²) ≤ 1?
Both sides are non-negative, so squaring does not change the result: the two checks are equivalent.
sqrt() is expensive and the check runs 10⁸ times, so skipping it makes the loop faster.

### 1.6 Why 10⁸ points?
- **Accuracy:** the Monte Carlo error shrinks like 1/√n. With n = 10⁸ the typical error is about 0.00016.
- **Timing:** with few points the run takes microseconds, so the cost of creating processes/threads
  would be larger than the work itself and the speedup would be meaningless.
  With 10⁸ points the run takes about a second, so the overhead is small compared to the computation.

### 1.7 Embarrassingly parallel
Every point is independent of every other point: no worker needs data from another worker.
We can split the points among N workers with no communication during the work,
and only add the counts at the end.