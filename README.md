# Monte Carlo Estimation of π: Sequential vs Multiprocessing vs Multithreading

> **STARTER VERSION.** The core functions are empty, with `TODO` comments that list the steps.
> They are in `src/monte_carlo.c`, `src/sequential.c`, `src/multiprocessing.c`, `src/multithreading.c`,
> and `make_seed()`, `share_of()`, `estimate_pi()` in `src/utils.c`.
> The program compiles and runs, but the modes report "TODO: not implemented" until you write them.
> Follow [TASKS.md](TASKS.md). `make test` tells you when everything works.

**ENCS3390 Operating Systems, Project 1 (Fall 2026/2027), Birzeit University**

One C program for Linux that estimates π with **10⁸ random points** in three ways and compares
their wall-clock time, their speedup, and the theoretical limit from Amdahl's Law.

> No benchmark numbers are included in this repository. All results must come from running the
> program on your own machine (at least 4 cores, as the project requires).

---

## 1. The math

Pick random points (x, y) uniformly in the unit square [0,1] × [0,1] (area = 1).
The quarter circle of radius 1 inside it has area π/4. A point is inside if **x² + y² ≤ 1**.

```
inside / total  ≈  (π/4) / 1      =>      π ≈ 4 × inside / total
```

The error shrinks like 1/√n. With n = 10⁸ the typical error is about 1.6 × 10⁻⁴.
Every point is independent of every other point, which makes this problem *embarrassingly parallel*:
split the points among N workers and add up their counts at the end.

## 2. Objectives (from the project PDF)

1. **Naive sequential**: all 10⁸ iterations in one loop on the main thread.
2. **Multiprocessing**: split the work evenly over N processes, and send the counts back with **pipes**.
3. **Multithreading**: split the work evenly over N threads (N from the command line), with local counts and safe aggregation.
4. **Automated profiling**: wall-clock time for each method, and **Speedup = T_seq / T_parallel**.
5. **Report**: test N = 2, 4, 8, 16. Calculate Amdahl's limit from the **measured serial fraction**
   (see [docs/AMDAHL.md](docs/AMDAHL.md)).

## 3. Repository structure

```
ENCS3390-Operating-Systems-Project/
├── README.md
├── TASKS.md                  ordered checklist of everything to do (no solutions)
├── Makefile
├── .gitignore
├── .vscode/tasks.json        Ctrl+Shift+B = make in VS Code
├── include/
│   ├── project.h             run_result_t, amdahl_profile_t, all approach prototypes
│   └── utils.h               timing, seeds, workload split, pipe I/O, parsing
├── src/
│   ├── main.c                command-line parsing, chooses the mode
│   ├── monte_carlo.c         count_inside(): the core loop used by ALL approaches
│   ├── sequential.c          approach 1 (+ the instrumented version for Amdahl)
│   ├── multiprocessing.c     approach 2: fork() + pipe() + waitpid()
│   ├── multithreading.c      approach 3: pthread_create() + mutex + pthread_join()
│   ├── benchmark.c           runs/repeats, speedup, summary table, CSV, Amdahl calculation
│   └── utils.c               helper implementations
├── scripts/
│   └── run_experiments.sh    runs ALL report experiments and saves them to results/
├── tests/
│   └── run_tests.sh          fast correctness tests (small point counts)
├── results/                  your real outputs go here
└── docs/
    ├── AMDAHL.md             serial/parallel sections and how they are measured
    ├── STUDY_GUIDE.md        reading order, self-check questions, practice modifications
    └── REPORT_OUTLINE.md     what to put in the PDF report
```

## 4. Technologies and Linux libraries

| Purpose | API | Header |
|---|---|---|
| Processes | `fork()`, `_exit()`, `waitpid()`, `kill()` | `unistd.h`, `sys/wait.h`, `signal.h` |
| IPC | `pipe()`, `read()`, `write()`, `close()` | `unistd.h` |
| Threads | `pthread_create()`, `pthread_join()`, `pthread_mutex_*` | `pthread.h` |
| Random numbers | `rand_r()` (each worker owns its own state) | `stdlib.h` |
| Timing | `clock_gettime(CLOCK_MONOTONIC / CLOCK_PROCESS_CPUTIME_ID)` | `time.h` |
| CLI | `getopt_long()` | `getopt.h` |

C11 + GNU extensions, compiled with `gcc -O2 -Wall -Wextra -Wpedantic -pthread`.

## 5. Build

```bash
sudo apt update && sudo apt install -y build-essential   # gcc + make (first time only)
make            # builds ./pi_estimator
make clean      # removes build files
make debug      # -g -O0, for gdb
make asan       # AddressSanitizer build (memory errors)
make tsan       # ThreadSanitizer build (race conditions)
```

> After `make asan`/`make tsan`/`make debug`, run `make clean && make` before measuring.
> Sanitizer builds are much slower.

## 6. Usage

```bash
./pi_estimator                                   # = --mode benchmark (full PDF table)
./pi_estimator --mode sequential
./pi_estimator --mode process --workers 4
./pi_estimator --mode thread  --workers 4
./pi_estimator --mode all     --workers 4        # sequential + process + thread, with speedups
./pi_estimator --mode benchmark --repeat 5 --csv results/bench.csv
./pi_estimator --mode amdahl                     # serial-fraction measurement + Amdahl limits
./pi_estimator --help
```

| Option | Meaning | Default |
|---|---|---|
| `-m, --mode` | `sequential`, `process`, `thread`, `all`, `benchmark`, `amdahl` | `benchmark` |
| `-w, --workers N` | processes/threads (1 to 1024) | 4 |
| `-p, --points P` | total points. **Keep 10⁸ for the report**; smaller values are for testing only | 100000000 |
| `-r, --repeat R` | repeat each configuration R times and report the **median** time | 1 |
| `-s, --seed S` | fixed base seed (reproducible output, for testing/debugging) | time + pid |
| `-c, --csv FILE` | save the benchmark table as CSV | none |

### The modes

- **sequential**: `count_inside(10⁸)` in one loop on the main thread.
- **process**: the parent creates one pipe and one child per worker. Each child computes its share
  with its own seed, writes one `uint64_t` into its pipe, and calls `_exit()`. The parent reads all
  the pipes, sums the counts, and `waitpid()`s every child (no zombies).
- **thread**: creates N threads. Each counts locally, then adds to a shared total **once**, under a
  mutex. The main thread `pthread_join()`s all of them.
- **all**: the three above for one N, with speedups.
- **benchmark**: sequential, then processes and threads with N = 2, 4, 8, 16. It prints the PDF table.
- **amdahl**: runs the naive sequential code with time markers and prints the serial fraction, P,
  and S(N). See [docs/AMDAHL.md](docs/AMDAHL.md).

### Output format

```
<Mode>          N=<n>  inside=<count>  pi=<estimate>  |error|=<|pi_est - pi|>  time=<s> s  speedup=<S>
```

followed (in benchmark mode) by the summary table:

```
Execution Mode   Workers (N)  Total Exec. Time (s)   Speedup (S)
Sequential       1            <your value>           1.0 (Baseline)
Multiprocessed   2            <your value>           <your value>
...
```

## 7. Design decisions (be ready to defend these)

- **Same kernel for everyone.** All three approaches call `count_inside()`, so the comparison
  measures only *how the work is split*.
- **Workload split.** `share_of()` gives each worker `total / N` points, and the first `total % N`
  workers get +1. 10⁸ divides exactly by 2, 4, 8 and 16; the +1 rule handles any other N.
- **Independent random streams.** `rand()` has one hidden global state, which is not thread-safe.
  `rand_r(&seed)` keeps its state in a variable each worker owns. Seeds mix time (ns), pid and
  worker id through a bit mixer. Threads share one pid, so the worker id keeps their seeds apart.
- **No shared counter in the loop.** Each worker counts locally. Threads lock a mutex **once**
  (N locks in total, not 10⁸). Processes cannot share variables at all, so each sends its count
  through its own pipe.
- **Pipes.** One pipe per child, so the results never mix. The parent closes each write end right
  after `fork()`, so if a child dies, `read()` sees EOF instead of blocking forever. `read_all`
  and `write_all` handle short reads/writes and `EINTR`.
- **Timing.** `clock_gettime(CLOCK_MONOTONIC)` has nanosecond resolution and never jumps when the
  clock is adjusted. The PDF says "the time function", but `time()` only counts whole seconds,
  which is too coarse here. The timer covers process/thread creation and joining, because that
  overhead is a real cost of each approach.
- **Integer types.** `uint64_t` for point counts (10⁸ fits in `int`, but this removes any
  overflow risk if the count is increased).
- **Error handling.** Every `pipe`/`fork`/`waitpid`/`pthread_*` result is checked. If `fork`
  fails half-way, the children already created are killed and reaped. Allocated memory, pipe file
  descriptors and the mutex are always released.

## 8. Running the experiments for the report

```bash
make clean && make
./scripts/run_experiments.sh 5     # 5 runs per configuration, median reported
```

This writes into `results/`:

- `system_info_<date>.txt`: `lscpu`, `nproc`, `free -h`, OS, gcc version, VM detection
- `amdahl_<date>.txt`: 3 independent Amdahl measurements
- `benchmark_<date>.txt` and `.csv`: all 9 rows of the PDF table

Tips for clean measurements:

- Close the browser and other heavy apps.
- Plug in your laptop.
- If you use a VM, give it at least 4 cores.
- Take screenshots of the terminal output for the report.

You can also run single rows by hand, e.g. `./pi_estimator --mode process --workers 8 --repeat 5`.

## 9. Testing

```bash
make test
```

`tests/run_tests.sh` uses 2 × 10⁶ points and checks:

- π is accurate in every mode for N = 1, 2, 3, 4, 7, 8, 16
- a fixed seed gives identical results
- processes and threads produce the **identical** count for the same seed (same work split)
- workers don't duplicate each other's random numbers
- an uneven split works
- bad arguments are rejected
- the benchmark and amdahl modes run

Memory and thread checks:

```bash
make asan && ./pi_estimator --mode process --workers 8 --points 1000000
make tsan && ./pi_estimator --mode thread  --workers 8 --points 1000000
valgrind --leak-check=full --trace-children=yes ./pi_estimator --mode process -w 4 -p 200000
```

## 10. Where to start studying

Follow [TASKS.md](TASKS.md) from top to bottom. Read [docs/STUDY_GUIDE.md](docs/STUDY_GUIDE.md). It gives a reading order, self-check questions,
and practice code modifications similar to what may be asked in the discussion.
