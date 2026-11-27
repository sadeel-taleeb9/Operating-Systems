# Study guide: what to read, in what order

Read the files in this order. Each step builds on the one before.
For each file, you should be able to answer the questions below **without looking**.

## 1. `src/monte_carlo.c`: the math (about 10 lines)
- Why `x*x + y*y <= 1.0` and not `sqrt(...)`?
- Why `rand_r(seed)` and not `rand()`?
- Why is `inside` a local variable?
- Why `uint64_t`? (Hint: the maximum value of `int` is about 2.1 × 10⁹. That is fine for 10⁸,
  but what about 10¹⁰ points? `uint64_t` removes the worry.)

## 2. `include/project.h` and `include/utils.h`: the "table of contents"
- What does `run_result_t` hold?
- Which file implements which function?

## 3. `src/utils.c`: the helpers
- `now_wall()`: why `CLOCK_MONOTONIC` and not `time()`?
- `make_seed()`: how do threads (same pid!) still get different seeds?
- `share_of()`: what does each of 3 workers get for 10 points? (4, 3, 3)
- `read_all()`/`write_all()`: why loop? What do `EINTR` and a return value of 0 mean?

## 4. `src/sequential.c`: approach 1
- Where exactly does the timer start and stop?
- In `run_sequential_profiled()`: which lines are serial and which are parallelizable? (See docs/AMDAHL.md.)

## 5. `src/multiprocessing.c`: approach 2 (the most important for the discussion)
- What does `fork()` return in the parent? In the child? On error?
- Why does the parent `close(fd[1])` right after `fork()`?
- Why does the child close the read ends it inherited?
- Why `_exit()` and not `exit()` or `return`?
- What is a zombie, and which line prevents it?
- What does `WIFEXITED`/`WEXITSTATUS` check?

## 6. `src/multithreading.c`: approach 3
- Why does each thread get its own `args[i]`? What breaks if you pass `&i`?
- What is the race condition the mutex prevents? Show it step by step (read, add, write).
- Why lock only once per thread, not once per point?
- Why is it safe to read `shared.total_inside` after `pthread_join()`?

## 7. `src/benchmark.c` and `src/main.c`: running and reporting
- How is speedup computed? Why the **median** of several runs?
- How does `--mode amdahl` compute P? Why does it never use a parallel speedup?

---

## Practice modifications (the kind of thing a professor asks in a discussion)

Try each one. Then undo it with `git checkout -- <file>`.

1. Make the multithreaded version use **a single global counter, updated inside the loop with a
   mutex** (lock for every point). Measure how much slower it gets. Why?
2. Remove the mutex, but keep the shared `total += local`. Run `make tsan` and read the report.
3. Give every worker **the same seed** (`make_seed(0)`). What happens to the accuracy with N = 16?
   (Look at `inside`: it becomes N × one worker's count.)
4. In the parent, **forget `close(fd[1])`**, then make a child crash (`_exit(1)` before writing).
   What happens to `read()`?
5. Comment out the `waitpid` loop and add `sleep(20)` at the end of `run_multiprocessing`.
   In another terminal, run `ps aux | grep pi_estimator`. Do you see `<defunct>`?
6. Use **one shared pipe** for all children instead of one pipe per child. Why is it still correct?
   (Hint: writes ≤ `PIPE_BUF` bytes are atomic.)
7. Return the thread's count through `pthread_exit()`/`pthread_join()`'s second argument instead
   of a mutex.
8. Add a `--mode pthread-array` where each thread writes `results[id]` and the main thread sums
   after joining. Why does this need no mutex?
