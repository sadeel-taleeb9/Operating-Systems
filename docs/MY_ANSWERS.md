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