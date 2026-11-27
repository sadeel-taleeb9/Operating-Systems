# Report outline (fill in with YOUR real measurements only)

Short PDF, following the "Report Guide" in the project specification.

1. **Title page**: course, project, name, student ID, date.
2. **Machine and environment.** Copy these from `results/system_info_*.txt`:
   - CPU model, physical cores, logical CPUs (threads per core), CPU speed (MHz), memory
   - OS and version; native, VM, or WSL2 (if VM: cores allocated, at least 4)
   - Language (C, standard used, gcc version), IDE (e.g. VS Code)
3. **Implementation summary** (half a page):
   - Sequential, Multiprocessing (fork + one pipe per child + waitpid), Multithreading (pthreads + local count + mutex once).
   - Random seeds: `rand_r` with a per-worker seed made from time, pid and worker id.
   - Timing: `clock_gettime(CLOCK_MONOTONIC)`. Explain why not `time()` (1 s resolution).
4. **Screenshots of results**: terminal output of `--mode benchmark` and `--mode amdahl`.
5. **Performance summary table**: the PDF's table, filled from `results/benchmark_*.csv`.
   Say how many runs each time is the median of.
6. **Amdahl's Law**:
   - The serial and parallelizable sections table (from `--mode amdahl`)
   - f = T_serial / T_total, P = 1 − f
   - S(2), S(4), S(8), S(16), and S_max
   - One sentence: P was measured with time markers, not from the measured speedup.
7. **Conclusion**: measured vs theoretical speedup for each N; why N > cores stops helping;
   processes vs threads; overhead; accuracy of π (all runs close to 3.1416).
