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
## Phase 2 — Chapter 3

### 2.1 Memory layout (slide 3.7)
- Global variable → **data** section (or bss if not initialized)
- Local variable → **stack**
- Memory from malloc/calloc → **heap**
- In our project: `pids` and `read_fd` (calloc) are on the heap; `local` and `inside` are on the stack.
  fork() copies all of these sections into the child.

### 2.2 16 processes on 4 cores (slide 3.9)
At most 4 can be **Running** at once. The others are in the **Ready** state (in the ready queue),
waiting for a core. The parent is in the **Waiting** state while it blocks in read() / waitpid().

### 2.3 Why does the child inherit the file descriptors?
fork() duplicates the parent, including its table of open files (`files` in task_struct).
So the child's fd[0] and fd[1] point to the same pipe as the parent's. This is exactly
what lets a parent and child communicate through an ordinary pipe.

### 2.4 Context switch (slide 3.17)
It is pure overhead because the CPU does no useful work while it saves the old process's
state (PCB) and loads the new one. When N is larger than the number of cores, the OS
keeps switching between workers, so time is lost and the speedup stops improving or drops.

### 2.5 Return value of fork() (slide 3.23)
- In the parent: the **child's pid** (> 0)
- In the child: **0**
- On error: **-1** (< 0), and no child is created

### 2.6 Program: practice/fork_demo.c
The child must `return` (or exit). Otherwise it continues the loop and forks too,
giving 7 children instead of 3.

### 2.7 Zombie vs orphan (slides 3.26–3.27)
- **Zombie:** the child has terminated, but the parent has not called wait() yet, so its
  entry stays in the process table.
- **Orphan:** the parent terminated without calling wait(). The child is adopted by
  init/systemd, which reaps it later.
- `wait()` returns the **pid** of the terminated child and stores its **exit status**
  (read with WIFEXITED / WEXITSTATUS).

### 2.8 IPC model of a pipe (slide 3.30)
A pipe is **message passing**: write() = send, read() = receive, and the data goes through
a buffer inside the kernel. The processes share no variables, and the kernel manages the
buffer, so there is no race on user data and no mutex is needed.

### 2.9 Race condition (slide 3.43)
`counter++` is 3 steps: `reg = counter`, `reg = reg + 1`, `counter = reg`.
Example with counter = 5 and two threads:
T1 reads 5 → T2 reads 5 → T1 writes 6 → T2 writes 6.
Final value = 6 instead of 7: one update was lost.

### 2.10 Ordinary pipes (slides 3.51–3.52)
- `fd[0]` = read end, `fd[1]` = write end. The pipe is unidirectional.
- After fork() **both** processes have both ends, so each closes the end it does not use:
  1. read() returns 0 (EOF) only when **all** write ends are closed. If the parent kept
     fd[1] open and a child died, the parent's read() would block forever.
  2. Unused file descriptors are a resource leak.

### 2.11 Program: practice/pipe_demo.c
The child (producer) writes a number into fd[1]; the parent (consumer) reads it from fd[0].
read() blocks until the data arrives (blocking receive, slide 3.50).

## Phase 4 — Design

### 4.1 Flowchart

```mermaid
flowchart TD
    A["Start: main()"] --> B["Parse arguments: --mode, --workers, --points"]
    B --> C{"Valid arguments?"}
    C -- No --> X["Print error and exit 1"]
    C -- Yes --> D{"Which mode?"}
    D -- sequential --> S["run_sequential: one loop on main thread"]
    D -- process --> P["run_multiprocessing: N children + N pipes"]
    D -- thread --> T["run_multithreading: N threads + mutex"]
    D -- benchmark --> B2["Sequential, then processes and threads for N = 2, 4, 8, 16"]
    D -- amdahl --> AM["Sequential with time markers: serial vs parallelizable"]
    S --> R["Compute pi = 4 x inside / total"]
    P --> R
    T --> R
    B2 --> R
    AM --> R
    R --> O["Print pi, time, speedup"]
    O --> E["End"]
```

### 4.2 Pseudocode

**Sequential**
```
start timer
seed = make_seed(0)
inside = count_inside(TOTAL, seed)
stop timer
pi = 4 * inside / TOTAL
```

**Multiprocessing**
```
start timer
for i = 0 .. N-1:
    create pipe i
    fork
    CHILD:  close read end; seed = make_seed(i)
            local = count_inside(share_of(i), seed)
            write local into pipe; close; _exit(0)
    PARENT: close write end; save pid and read end
for i = 0 .. N-1:
    read local from pipe i; total += local; close pipe i
for i = 0 .. N-1:
    waitpid(child i); check exit status
stop timer
```

**Multithreading**
```
start timer
for i = 0 .. N-1:
    args[i] = { id = i, points = share_of(i), shared }
    pthread_create(thread i, args[i])
THREAD: seed = make_seed(id); local = count_inside(points, seed)
        lock mutex; shared.total += local; unlock
for i = 0 .. N-1:
    pthread_join(thread i)
stop timer
```

### 4.3 Work split
- Every worker gets `TOTAL / N` points.
- The remainder `TOTAL % N` is given one point at a time to the first workers.
- Example: N = 3 → 33,333,334 + 33,333,333 + 33,333,333 = 100,000,000.
- For N = 2, 4, 8, 16 the division is exact (10⁸ is divisible by 16), so all shares are equal.

### 4.4 Where the timer starts and stops
- **Sequential:** just before the loop → just after it.
- **Processes:** before the first `pipe()`/`fork()` → after the last `waitpid()`.
- **Threads:** before the first `pthread_create()` → after the last `pthread_join()`.
- Creating and waiting for workers **is included** on purpose. It is a real cost of
  parallelism, so the comparison with the sequential version is fair.
- I use `clock_gettime(CLOCK_MONOTONIC)` (nanosecond resolution) instead of `time()`
  (whole seconds only).

### 4.5 Errors and how they are handled

| Error | Handling |
|---|---|
| Bad argument (`--workers 0`, `abc`, unknown mode) | Print error, exit with code 1 |
| `malloc` / `calloc` fails | Print error, free what was allocated, return -1 |
| `pipe()` fails | Stop creating workers, kill the children already created, wait for them |
| `fork()` fails | Same as above, so no orphan or zombie children are left |
| `read()` gets fewer bytes (child died) | Mark the run as failed |
| Child exits with non-zero status | Detected by `WIFEXITED` / `WEXITSTATUS` → failed |
| `pthread_create()` fails | Join the threads already created, then return -1 |
| Any failure | Close all pipe ends, destroy the mutex, free memory |
## Phase 5 — Sequential

### 5.6 Why uint64_t for the counters?
The largest `int` is 2,147,483,647 (about 2.1 × 10⁹). 10⁸ fits, but `uint64_t` goes up
to about 1.8 × 10¹⁹. So the program stays correct if the number of points is increased
(e.g. 10¹⁰), with no risk of integer overflow. Counts are never negative, so an
unsigned type fits naturally.

### Notes
- `(double)` in estimate_pi avoids integer division (inside / total would be 0).
- `rand_r(&seed)` keeps its state in a variable owned by each worker, so it is safe
  with threads. `rand()` uses one hidden global state shared by all threads.
  ## Phase 6 — Multiprocessing

### 6.7 Why _exit() and not exit()?
After fork() the child has a copy of the parent's stdio buffers. exit() flushes them,
so text could be printed twice, and it runs the parent's atexit handlers.
_exit() ends the process immediately without doing any of that.

### 6.8 What if waitpid() is called right after each fork()?
The parent would wait for child 0 to finish before creating child 1, and so on.
The children would run one after another, not at the same time, so the program would
become sequential (time ≈ sequential time + overhead, speedup ≤ 1).
That is why all children are created first, and the parent waits only after that.

### 6.9 If the parent forgets close(fd[1]) and a child dies before writing?
read() returns 0 (EOF) only when ALL write ends of the pipe are closed. The parent itself
still holds a write end, so read() never sees EOF and blocks forever: the program hangs.
Closing the unused write end lets the parent detect the dead child (read returns 0).

### Observation with make_seed() still returning 0
All children used the same seed, so they generated identical points. `inside` was an exact
multiple of N, because every child returned the same count. This shows why every worker
needs a different seed (fixed in Phase 8).
## Phase 7 — Multithreading

### 7.6 Why not update the shared variable inside the loop?
1. **Correctness:** `total++` from many threads at once is a race condition
   (read-modify-write, slide 3.43). Updates would be lost.
2. **Speed:** protecting it with a mutex inside the loop means up to 10⁸ lock/unlock
   operations. The threads would spend their time waiting for each other, so the program
   could be slower than the sequential one. Updating a cache line shared by all cores also
   makes it bounce between cores.
Counting in a local variable and adding once at the end needs only N lock operations.

### 7.7 Two ways to combine the results safely
1. **Mutex (used in my code):** each thread locks, adds its local count to the shared
   total once, and unlocks.
2. **Result per thread, no mutex:** each thread writes only its own slot (e.g. `results[id]`,
   or its own args struct). The main thread adds the slots **after** `pthread_join`.
   No slot is written by two threads, and join guarantees the writes are finished.
   (Another option is returning the value through `pthread_exit` / `pthread_join`.)
   ## Phase 8 — Random seeds

### 8.1 Why is rand() not safe with threads?
rand() keeps its state in one hidden global variable shared by the whole process.
Threads calling it at the same time race on that state (sequences can repeat or get
corrupted), and they also slow each other down. rand_r(&seed) keeps the state in a
variable owned by each worker, so there is no shared state.

### 8.2 What if every worker uses the same seed?
Every worker generates exactly the same points, so the program counts the same points
N times. With N = 4 there are really only 25 million different points, not 100 million.
I saw this: `inside` was an exact multiple of N, and the error was larger than in the
sequential run (0.00026 vs 0.000057).

### 8.3 How the seeds are made
seed = mix(time in nanoseconds XOR pid XOR worker_id), as the PDF suggests.
A bit mixer (splitmix64) makes close inputs give very different seeds.
With `--seed S`, the time and pid are replaced by S, so results are reproducible.

### 8.4 Threads share one pid. How do their seeds differ?
The worker id (0, 1, 2, ...) is always mixed into the seed. Threads have the same pid
and almost the same time, but different ids, so they get different seeds.

### 8.5 Reproducibility
Running twice with the same `--seed` gives the identical `inside` value.
## Phase 9 — Timing and Speedup

### 9.1 Wall-clock time vs CPU time
- **Wall-clock time:** the real time that passes, like a stopwatch. It includes waiting.
- **CPU time:** the time the CPU spent executing the program, summed over all cores.
- Test: `time ./pi_estimator --mode thread --workers 8` printed a `user` (CPU) time several
  times larger than `real` (wall), because 8 threads ran at the same moment.
- Speedup uses **wall-clock time**, because the goal is to finish sooner. Parallelism does not
  reduce the total CPU work (it usually adds a little).

### 9.2 Why not time()? What instead?
`time()` counts whole seconds only. The runs take 0.1 to 0.6 s, so it would show 0 or 1.
I use `clock_gettime(CLOCK_MONOTONIC)`: nanosecond resolution, and it never jumps if the
system clock is changed. (`clock()` is also wrong here: it measures CPU time, summed over threads.)

### 9.3 Should the time include creating processes/threads?
Yes. fork(), pipe(), pthread_create(), waitpid() and pthread_join() are a real cost of each
parallel approach; the user waits for them too. Leaving them out would overstate the speedup.
The timer starts before the first worker is created and stops after the last one is collected.

### 9.4 Speedup
Speedup S = T_sequential / T_parallel. Computed automatically in benchmark.c.

### 9.5 Why the median of several runs?
Each run is disturbed differently by other programs, the OS, and CPU frequency changes.
One slow run pulls the **average** up, but the **median** ignores such outliers, so it is
a more stable value to compare.
## Phase 10 — Amdahl's Law

### 10.1 Slide example check
75% parallel, 25% serial, N = 2:  S = 1 / (0.25 + 0.75/2) = 1 / 0.625 = **1.6** ✓

### 10.2 Symbols
The slides use S for the serial portion; the project PDF uses S for Speedup.
In my report:
- **f** = serial fraction (the slides' S)
- **P = 1 − f** = parallelizable fraction
- **S(N)** = theoretical speedup with N workers
- **Measured speedup** = T_sequential / T_parallel

### 10.3 Serial vs parallelizable sections of the naive code
- Serial (before): program start → loop start (argument parsing, seed, counter init)
- Parallelizable: the Monte Carlo loop (independent iterations)
- Serial (after): loop end → result printed (compute pi, printf)

### 10.4 Time markers
Four markers with clock_gettime (CPU time and wall time): start of main(), loop start,
loop end, after printing. Each section's time is the difference between two markers.

### 10.5 Measured serial fraction (trial run; final values from Phase 11)
| Section | CPU time (s) |
|---|---|
| Serial: start → loop start | 0.000004330 |
| Parallelizable: Monte Carlo loop | 0.859633154 |
| Serial: loop end → result printed | 0.000068635 |
| Total | 0.859706119 |

Serial time ≈ 73 µs out of 0.86 s.
f = 0.000072965 / 0.859706119 = **8.487 × 10⁻⁵** (0.0085 %), so **P = 0.999915**.
The serial part is tiny because the problem is embarrassingly parallel: almost all the
time is the loop, and the loop can be split among workers.

### 10.6 Theoretical speedup S(N) = 1 / ((1 − P) + P/N)
| N | S(N) |
|---|---|
| 2 | 1.9998 |
| 4 | 3.9990 |
| 8 | 7.9953 |
| 16 | 15.9797 |
| ∞ | 1/f ≈ 11,783 |

Theory says the speedup is almost equal to N. My measured speedup with N = 4 was 3.69,
lower than 4.00. The gap is not caused by the serial part (it is almost zero), but by
costs Amdahl's Law does not model (see 10.8).

### 10.7 Why not use the measured speedup to get the serial fraction?
It is circular reasoning. If f is computed from the measured speedup, Amdahl's Law will
match the measurement by construction, so it can no longer be used to judge it.
It would also blame every real overhead (creating workers, pipes, hyper-threading,
slower E-cores) on the "serial part", even though those costs do not exist in the
sequential code.

### 10.8 Does Amdahl's Law account for modern multicore systems? (slide 4.14)
No. It assumes N identical cores and no extra cost for running in parallel. In reality:
- creating processes/threads and collecting results adds overhead,
- my CPU is hybrid: 6 fast P-cores (with Hyper-Threading) and 4 slower E-cores,
- two hyper-threads share one physical core,
- cores share cache and memory bandwidth,
- the CPU lowers its clock speed when many cores are busy (turbo is highest on one core),
- the OS and other programs also use the CPU.
So the measured speedup is lower than S(N).
## Phase 12 — Code review
- AddressSanitizer (make asan): all three modes ran with no memory errors.
- ThreadSanitizer (make tsan): 8 threads, no data race reported.
- Valgrind (--trace-children=yes, 4 processes): 0 errors in the parent and every child.
- Bad input and uneven splits are covered by the automated tests (32/32 pass).

## Phase 14 — Discussion preparation

### 14.1 multiprocessing.c in one paragraph
For each worker: pipe() → fork(). The child closes the read ends, computes its share with its
own seed, writes one uint64_t into its pipe and calls _exit(). The parent closes each write end,
then reads every pipe and adds the counts, then waitpid()s every child and checks its exit status.
The timer covers creation → last waitpid.

### 14.2 multithreading.c in one paragraph
Each thread gets its own args[i] (id, number of points, pointer to the shared struct).
It counts in a local variable, then locks the mutex once, adds to the shared total and unlocks.
The main thread pthread_join()s all threads, destroys the mutex and frees memory.

### 14.3 Process vs thread
| | Process | Thread |
|---|---|---|
| Memory | Own address space (copy after fork) | Shares code, data, heap, files; own stack + registers |
| Cost | Heavy to create and switch | Light |
| Communication | IPC needed (pipe) | Shared variables (need synchronization) |
| A crash | Affects only that process | Can bring down the whole process |

### 14.4 Why do processes need a pipe, but threads don't?
After fork() each child has a separate copy of memory, so a variable it changes is invisible
to the parent: it must send the result through IPC. Threads already share one memory.

### 14.5 Race condition in our project
Several threads doing `total += local` at the same moment (read-modify-write) can lose updates.
Prevented with a mutex, updating only once per thread.

### 14.6 Zombie
A child that has finished but has not been waited for. Prevented by the waitpid() loop in
run_multiprocessing().

### 14.7 Why doesn't the speedup reach N?
Only 6 fast P-cores and 10 physical cores (4 slower E-cores); hyper-threads share a core;
the all-core clock speed is lower; there is overhead for creating and collecting workers.
Measured: 3.82 at N = 4, 7.49 at N = 16.

### 14.8 How did I compute the serial fraction?
Time markers (CPU time) in the sequential code at program start, loop start, loop end and after
printing. f = serial time / total time = 1.396 × 10⁻⁴ (median of 3 runs), P = 1 − f.
Not derived from the measured speedup.