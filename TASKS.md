# ENCS3390 — Project 1: Complete Task List (in order)

> **Deadline:** Saturday 28/11/2026 at midnight · **Individual** project · the discussion includes **live code changes**
>
> **References:**
> - `PDF` = the project specification (ENCS3390_Project1_Fall2026.pdf)
> - `Ch3` = Chapter 3 slides: Processes
> - `Ch4` = Chapter 4 slides: Threads & Concurrency
>
> **How to use this file on GitHub:**
> - Tick `[x]` when you finish a task.
> - **Commit** after each phase, e.g. `git commit -m "Phase 5 done"`.
> - The ✍️ questions have **no answers here on purpose**. Write your own answer under each question, or in `docs/MY_ANSWERS.md`.

---

## 📅 Suggested schedule

| When | Phases |
|---|---|
| Friday morning | 0 → 3 (setup and concepts) |
| Friday afternoon | 4 → 8 (write and understand the code) |
| Friday evening | 9 → 12 (timing, Amdahl, experiments, code review) |
| Saturday | 13 → 15 (report, discussion prep, submission) |

---

## Phase 0 — Environment setup

- [x] **0.1** Choose a Linux environment: native Ubuntu, a VM, or WSL2.
  - If you use a VM: give it **at least 4 cores** (`PDF`).
- [x] **0.2** Run `nproc`, `lscpu` and `free -h`, and record:
  - number of physical cores
  - threads per core
  - CPU speed
  - memory
- [x] **0.3** Install the tools: `sudo apt install build-essential git valgrind`
- [x] **0.4** Create a **private** GitHub repository and push the project to it.
- [x] **0.5** Open the project in VS Code.
  - Install the C/C++ extension.
  - If you use WSL, also install the WSL extension.
- [x] **0.6** Run `make`, then `make test`.
  - In the starter version, the tests **fail** until you finish Phases 5–8. That is expected.
- [x] **0.7** ✍️ **Question:** Why does the project require at least 4 cores? What would happen to the results on a 2-core machine?

---

## Phase 1 — Understand the problem (Monte Carlo)
- [x] **1.2** Draw on paper: the square, the quarter circle, and some points inside and outside it.
- [x] **1.3** Derive `π ≈ 4 × inside / total` yourself from the ratio of the two areas.
- [x] **1.4** ✍️ **Question:** 1000 points, 790 inside. What is the estimate of π?
- [x] **1.5** ✍️ **Question:** Why check `x² + y² ≤ 1` instead of `sqrt(x² + y²) ≤ 1`?
- [x] **1.6** ✍️ **Question:** Why 10⁸ points? Give one reason about accuracy and one about time measurement.
- [x] **1.7** ✍️ **Question:** What does *embarrassingly parallel* mean? Why is our problem one?
The project needs at least 4 cores because speedup only comes from parallelism: workers running at the same moment on different cores. On a 2-core machine, at most 2 workers can run at once. With N = 4, 8 or 16, the extra workers only take turns on the same 2 cores (concurrency, slide 4.11), and switching between them adds context-switch overhead (slide 3.17). So the speedup would stop at about 2 and could even drop slightly as N grows. With 4 or more cores, we can actually observe how speedup changes as N increases.

---

## Phase 2 — Chapter 3 concepts (Processes)

- [x] **2.1** Review `Ch3` slide 3.7 (Memory Layout of a C Program).
  - ✍️ Where does each of these live: a global variable, a local variable, memory from `malloc`?
- [x] **2.2** Review the process states (slide 3.9).
  - ✍️ With 16 processes on 4 cores, what state are the extra processes in?
- [x] **2.3** Review the PCB and `task_struct`.
  - ✍️ Why does a child inherit the parent's file descriptors?
- [x] **2.4** Review the context switch (slide 3.17).
  - ✍️ Why does the slide call it *pure overhead*?
  - ✍️ How does it affect speedup when N is larger than the number of cores?
- [x] **2.5** Review the `fork()` code (slide 3.23).
  - ✍️ What does `fork()` return in the parent? In the child? On error?
- [x] **2.6** Write a separate small program (not inside the project): a parent forks 3 children, and each child prints its pid.
- [x] **2.7** Review process termination (slides 3.26–3.27).
  - ✍️ What is the difference between a zombie and an orphan?
  - ✍️ What does `wait()` return?
- [x] **2.8** Review the IPC models (slide 3.30).
  - ✍️ Is a pipe shared memory or message passing?
  - ✍️ Why does this model not need a mutex?
- [x] **2.9** Review the race condition (slide 3.43).
  - ✍️ Break `counter++` into its steps, and draw a scenario where an update is lost.
- [x] **2.10** Review ordinary pipes (slides 3.51–3.52).
  - ✍️ What is `fd[0]` for, and what is `fd[1]` for?
  - ✍️ Why must each side close the end it does not use?
- [x] **2.11** Write a separate small program: a child sends a number to its parent through a pipe.

---

## Phase 3 — Chapter 4 concepts (Threads)

- [x] **3.1** Review the single-threaded vs multithreaded diagram (slide 4.5).
  - ✍️ What do threads share? What does each thread have its own copy of?
- [x] **3.2** Review slide 4.4.
  - ✍️ Why is creating a process heavier than creating a thread?
- [x] **3.3** Review the five challenges (slide 4.10).
  - ✍️ Apply each one to our project: dividing activities, balance, data splitting, data dependency, testing.
- [x] **3.4** Review slide 4.11.
  - ✍️ What is the difference between concurrency and parallelism?
  - ✍️ What exactly happens with 16 threads on 4 cores?
- [x] **3.5** Review slide 4.13.
  - ✍️ Is our project data parallelism or task parallelism? Why?
- [x] **3.6** Review the multithreading models (slides 4.19–4.20).
  - ✍️ Which model does Linux use?
  - ✍️ What would happen to the speedup under Many-to-One?
- [x] **3.7** Review the Pthreads code (slides 4.25–4.27).
  - ✍️ Explain every line.
  - ✍️ Why is there no race condition on `sum` in the slide?
- [x] **3.8** Write a separate small program: 4 threads, each prints its number.
  - Try passing `&i` to the threads and observe the bug.

---

## Phase 4 — Design before coding

- [ ] **4.1** Draw a flowchart of the whole program:
  - parse the arguments
  - choose the mode
  - run it
  - print the results
- [ ] **4.2** ✍️ Write pseudocode for each of the three approaches.
- [ ] **4.3** ✍️ Design the work split:
  - How do you divide 10⁸ points among N workers?
  - What do you do if the division is not exact (e.g. N = 3)?
- [ ] **4.4** ✍️ Decide where each approach's timer starts and stops, so the comparison is fair.
- [ ] **4.5** ✍️ List every error that can happen (fork, pipe, pthread_create...) and how you will handle each one.

---

## Phase 5 — Helpers and Approach 1: Naive Sequential

Files: `src/utils.c`, `src/monte_carlo.c`, `src/sequential.c`

- [ ] **5.1** `share_of()`: the number of points for worker `id`. The shares must add up to `total` for any N.
- [ ] **5.2** `estimate_pi()`: compute π from the count.
- [ ] **5.3** `count_inside()`: generate n random points and return how many are inside the quarter circle.
- [ ] **5.4** `run_sequential()`: one loop on the main thread for all 10⁸ points (`PDF` Phase 1), with timing.
- [ ] **5.5** Run `./pi_estimator --mode sequential --points 2000000` and check that π is close to 3.1416.
- [ ] **5.6** ✍️ **Question:** Why `uint64_t` for the counters? What is the largest value an `int` can hold?

---

## Phase 6 — Approach 2: Multiprocessing

File: `src/multiprocessing.c`

- [ ] **6.1** For each worker: call `pipe()`, then `fork()`.
- [ ] **6.2** In the child:
  - close the read end
  - compute your share of the points
  - write the result into the pipe
  - close the pipe
  - exit with `_exit()`
- [ ] **6.3** In the parent:
  - close the write end
  - read each child's result
  - add the results together
- [ ] **6.4** Call `waitpid` for every child and check its exit status.
- [ ] **6.5** Handle `fork` or `pipe` failing half-way: no children may be left running, and no zombies.
- [ ] **6.6** Test with N = 2, 4, 8 and 16.
- [ ] **6.7** ✍️ **Question:** Why `_exit` and not `exit`?
- [ ] **6.8** ✍️ **Question:** If you call `waitpid` right after each `fork` inside the loop, what happens to the time?
- [ ] **6.9** ✍️ **Question:** If the parent forgets to close the write end, and a child dies before writing, what happens at `read()`?

---

## Phase 7 — Approach 3: Multithreading

File: `src/multithreading.c`

- [ ] **7.1** Take N from the command line (`PDF` Phase 3). (Already handled in `main.c`.)
- [ ] **7.2** Make a struct for the thread arguments, and give **each thread its own copy**.
- [ ] **7.3** Each thread counts in a **local** variable and adds to the total **once**, at the end, safely (`PDF` hint).
- [ ] **7.4** Call `pthread_join` for every thread.
  - Destroy the mutex, and free the memory.
- [ ] **7.5** Test with N = 2, 4, 8 and 16.
- [ ] **7.6** ✍️ **Question:** Why not update the shared variable inside the loop? (`PDF` hint)
- [ ] **7.7** ✍️ **Question:** Give two ways to combine the results safely, without a race condition.

---

## Phase 8 — Random number generation

File: `src/utils.c` → `make_seed()`

- [ ] **8.1** ✍️ Why is `rand()` not safe with threads?
- [ ] **8.2** ✍️ What happens if every worker gets the same seed? How does that affect the accuracy of π?
- [ ] **8.3** Make a different seed for each worker from time + pid + worker id (`PDF` hint).
- [ ] **8.4** ✍️ All threads share the same pid. How do you make sure each thread still gets a different seed?
- [ ] **8.5** Run with a fixed `--seed` and check that the result is identical every time.
- [ ] **8.6** Run `make test`. All tests must pass now.

---

## Phase 9 — Timing and Speedup

- [ ] **9.1** ✍️ What is the difference between wall-clock time and CPU time?
- [ ] **9.2** ✍️ Why is `time()` not good enough here? What is the alternative?
- [ ] **9.3** Measure the time of each of the three approaches.
  - ✍️ Should the measured time include creating the processes and threads? Defend your choice.
- [ ] **9.4** Compute `Speedup = T_sequential / T_parallel` (`PDF` Phase 4).
- [ ] **9.5** Repeat each experiment several times and take the median.
  - ✍️ Why is the median better than the average here?

---

## Phase 10 — Amdahl's Law ⚠️ (2 marks out of 10)

File: `src/sequential.c` → `run_sequential_profiled()`

- [ ] **10.1** Review `Ch4` slides 4.14–4.15.
  - Check the slide's example yourself: 75% parallel on 2 cores gives 1.6.
- [ ] **10.2** ✍️ Watch the symbols:
  - In the slides: **S = serial portion**
  - In the project PDF: **S = Speedup**
  - Decide how you will name them in the report so nobody gets confused.
- [ ] **10.3** In the sequential code, mark **which part is serial and which is parallelizable**.
- [ ] **10.4** Put **time markers** around each part (`PDF` note).
- [ ] **10.5** Compute the serial fraction = serial time ÷ total time, and from it compute P.
- [ ] **10.6** Compute S(N) for N = 2, 4, 8 and 16, and the upper limit as N → ∞.
- [ ] **10.7** ❌ **Do NOT** compute the serial fraction by putting the measured speedup into Amdahl's formula.
  - ✍️ Explain why that is wrong.
- [ ] **10.8** ✍️ Slide 4.14 asks: *"does the law take into account contemporary multicore systems?"* Answer it.

---

## Phase 11 — Experiments (on YOUR machine only)

- [ ] **11.1** Close all heavy programs, and plug in your laptop.
- [ ] **11.2** Run `make clean && make`. **Not** a sanitizer build.
- [ ] **11.3** Run all experiments and save the results in `results/`.
- [ ] **11.4** Take screenshots of the terminal output.
- [ ] **11.5** Fill in the table (from your real results only):

| Execution Mode | Workers (N) | Total Exec. Time (s) | Speedup | π |
|---|---|---|---|---|
| Sequential | 1 | | 1.0 (Baseline) | |
| Multiprocessed | 2 | | | |
| Multiprocessed | 4 | | | |
| Multiprocessed | 8 | | | |
| Multiprocessed | 16 | | | |
| Multithreaded | 2 | | | |
| Multithreaded | 4 | | | |
| Multithreaded | 8 | | | |
| Multithreaded | 16 | | | |

- [ ] **11.6** Fill in the Amdahl tables:

| | Run 1 | Run 2 | Run 3 |
|---|---|---|---|
| Serial time (s) | | | |
| Parallelizable time (s) | | | |
| Serial fraction | | | |
| P | | | |

| N | S(N) theoretical | Measured speedup (processes) | Measured speedup (threads) |
|---|---|---|---|
| 2 | | | |
| 4 | | | |
| 8 | | | |
| 16 | | | |

- [ ] **11.7** ✍️ Compare the theoretical and measured columns, and write **3 reasons** for the difference.
- [ ] **11.8** ✍️ Which N gave the best speedup? How does that relate to your number of cores?

---

## Phase 12 — Code review and debugging

- [ ] **12.1** Run `make asan` and try all three modes. **There must be no memory errors.**
- [ ] **12.2** Run `make tsan` with threads. **There must be no data races.**
- [ ] **12.3** Run `valgrind --leak-check=full --trace-children=yes`. **There must be no leaks.**
- [ ] **12.4** Check that bad input is rejected: `--workers 0`, `--workers abc`, `--mode xyz`.
- [ ] **12.5** Check that the workers' shares add up to exactly 10⁸ for any N.
- [ ] **12.6** Run `make clean && make` again before any measurement.

---

## Phase 13 — The report (short PDF)

- [ ] **13.1** Title page: course, project number, your name, student ID, date.
- [ ] **13.2** Machine specs:
  - CPU model
  - number of cores (physical and logical)
  - CPU speed
  - memory
- [ ] **13.3** Operating system and version.
  - Did you use a VM? How many cores did you give it?
- [ ] **13.4** Language and compiler version, and the IDE.
- [ ] **13.5** A short explanation of the three approaches, how the seeds are made, and how time is measured.
- [ ] **13.6** Screenshots of the results.
- [ ] **13.7** The performance table.
- [ ] **13.8** The Amdahl calculations:
  - the sections you measured
  - the value of P
  - S(N)
  - one sentence stating that you did not use the measured speedup in the calculation
- [ ] **13.9** **Conclusion:**
  - theoretical vs measured
  - processes vs threads
  - overhead
  - what happens when N is larger than the number of cores
- [ ] **13.10** Check the report: **no invented numbers**. Every number must appear in your screenshots or in `results/`.

---

## Phase 14 — Discussion preparation

### Questions to answer without looking at the code
- [ ] **14.1** Explain every line of `multiprocessing.c`.
- [ ] **14.2** Explain every line of `multithreading.c`.
- [ ] **14.3** What is the difference between a process and a thread? Answer in terms of memory, cost and communication.
- [ ] **14.4** Why do processes need a pipe, but threads don't?
- [ ] **14.5** What is a race condition? Where could one happen in our project?
- [ ] **14.6** What is a zombie? Which line in the code prevents it?
- [ ] **14.7** Why doesn't the speedup reach N?
- [ ] **14.8** How did you compute the serial fraction?

### Modifications to try yourself (then undo them with `git checkout -- <file>`)
- [ ] **14.9** Remove the mutex and run `make tsan`. What does it report?
- [ ] **14.10** Put the mutex **inside** the loop and measure the time. Why is it slower?
- [ ] **14.11** Give every worker the same seed. What happens to `inside`?
- [ ] **14.12** Remove the `waitpid` loop, add `sleep(20)`, and check `ps aux`. Do you see `<defunct>`?
- [ ] **14.13** Make each thread return its result through `pthread_join` instead of the mutex.
- [ ] **14.14** Use **one** pipe for all the children. Is the code still correct? Why?
- [ ] **14.15** Add a new command-line option from scratch.

---

## Phase 15 — Submission

- [ ] **15.1** The code compiles with **no warnings**.
- [ ] **15.2** Every mode works: sequential, process, thread, with N = 2, 4, 8 and 16.
- [ ] **15.3** The report is a PDF and contains every item the `PDF` asks for.
- [ ] **15.4** Final commit and push to GitHub.
- [ ] **15.5** Submit before **Saturday 28/11 at midnight**.
