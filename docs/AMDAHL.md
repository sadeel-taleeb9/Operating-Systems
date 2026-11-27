# Amdahl's Law: how this project measures it

## The rule from the PDF (2 marks out of 10)

> Do **not** find the serial part by putting the measured speedup into Amdahl's formula.
> Define which parts of the naive code are serial and which are parallelizable,
> put time markers around them, measure them, and divide serial time by total time.

That is exactly what `./pi_estimator --mode amdahl` does. It uses **only** the naive sequential
code. No parallel run is involved, so no measured speedup can leak into the calculation.

## The sections of the naive sequential program

The code is in `src/sequential.c`, function `run_sequential_profiled()`.

| Section | What happens there | Why it is that type |
|---|---|---|
| **Serial (before)**: start of `main()` → loop start | parse command-line arguments, choose mode, create seed, init counter | It must happen once, before any work can be split |
| **Parallelizable**: the Monte Carlo loop | 10⁸ independent iterations (`count_inside()`) | Each point is independent, so the loop can be cut into N chunks |
| **Serial (after)**: loop end → result printed | `pi = 4 * inside / total`, `printf` | It needs the *final* count, so it can only run after all the work is done |

The time markers are taken with:

- `now_cpu()`: `clock_gettime(CLOCK_PROCESS_CPUTIME_ID)` gives **CPU time** (the PDF's wording).
- `now_wall()`: `clock_gettime(CLOCK_MONOTONIC)` gives **wall-clock time** (shown for comparison).

In a single-threaded program that does no waiting, the two are almost equal.

## Calculation

```
serial time  T_s = T(serial before) + T(serial after)
total time   T   = T_s + T(parallelizable loop)
serial fraction  f = T_s / T          (= 1 - P)
P = 1 - f
S(N) = 1 / ((1 - P) + P / N)          for N = 2, 4, 8, 16
S_max = 1 / (1 - P)                   (N -> infinity)
```

The program prints all of these. Run it **3 or more times**, report each run, and use a typical value.
`scripts/run_experiments.sh` does this for you.

## What to expect (and how to explain it)

- The serial part is **tiny** (microseconds), while the loop takes about a second. So P is very
  close to 1, and Amdahl's limit is close to N. This is a **correct and expected** result for an
  embarrassingly parallel problem. Don't "fix" it.
- Your **measured** speedups will be lower than S(N). The reasons are things Amdahl's Law does not model:
  1. **Physical cores.** S(N) assumes N real processors. With N = 8 or 16 on a 4-core machine, the
     extra workers just take turns (time-sharing plus context switches).
     The program's extra column `S(min(N, CPUs))` shows the limit if N is capped at the number of
     logical CPUs. *This column is an additional recommendation, not a PDF requirement.*
  2. **Hyper-threading.** 2 logical CPUs on 1 physical core share execution units. They are not 2× faster.
  3. **Overhead that does not exist in the naive code.** `fork()`, creating pipes, `pthread_create()`,
     `waitpid()`/`pthread_join()`. This overhead is new *serial* work that parallelization adds.
  4. **Load imbalance.** The total time is set by the slowest worker.
  5. **Other programs and the OS** competing for the CPU, and CPU frequency changes (turbo/thermal).
- Processes vs threads: creating a process costs more than creating a thread, but for about
  1 s of work both costs are small, so their speedups are usually close.

## The wrong way (do NOT do this)

```
measured S = 3.6 with N = 4  ->  3.6 = 1/((1-P) + P/4)  ->  solve for P     <-- WRONG
```

This makes Amdahl's Law agree with your measurements by construction. Then it can't be used to
judge them.
