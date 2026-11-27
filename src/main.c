/*
 * main.c - command-line interface for the Monte Carlo Pi estimator.
 *
 * ENCS3390 Operating Systems - Project 1 (Fall 2026/2027)
 *
 * Examples:
 *   ./pi_estimator                                  (full benchmark table)
 *   ./pi_estimator --mode sequential
 *   ./pi_estimator --mode process --workers 4
 *   ./pi_estimator --mode thread  --workers 4
 *   ./pi_estimator --mode all     --workers 4
 *   ./pi_estimator --mode amdahl
 */
#include <getopt.h>
#include <stdio.h>
#include <string.h>

#include "project.h"
#include "utils.h"

static void usage(const char *prog)
{
    printf(
        "Usage: %s [options]\n"
        "\n"
        "Options:\n"
        "  -m, --mode MODE      sequential | process | thread | all | benchmark | amdahl\n"
        "                       (default: benchmark)\n"
        "  -w, --workers N      number of processes/threads (default: 4, max %d)\n"
        "  -p, --points P       total points (default: %llu = 10^8, as required)\n"
        "  -r, --repeat R       repeat each run R times and report the median time\n"
        "                       (default: 1)\n"
        "  -s, --seed S         fixed base seed (reproducible results, for testing)\n"
        "  -c, --csv FILE       save the benchmark table as CSV (benchmark mode)\n"
        "  -h, --help           show this help\n",
        prog, MAX_WORKERS, (unsigned long long)DEFAULT_TOTAL_POINTS);
}

int main(int argc, char *argv[])
{
    /* First thing in main: start of the program for the Amdahl measurement. */
    double program_start_wall = now_wall();
    double program_start_cpu  = now_cpu();

    const char *mode = "benchmark";
    int workers = 4;
    int repeat = 1;
    uint64_t total = DEFAULT_TOTAL_POINTS;
    const char *csv_path = NULL;

    static const struct option long_opts[] = {
        { "mode",    required_argument, NULL, 'm' },
        { "workers", required_argument, NULL, 'w' },
        { "points",  required_argument, NULL, 'p' },
        { "repeat",  required_argument, NULL, 'r' },
        { "seed",    required_argument, NULL, 's' },
        { "csv",     required_argument, NULL, 'c' },
        { "help",    no_argument,       NULL, 'h' },
        { NULL, 0, NULL, 0 }
    };

    int opt;
    uint64_t seed;
    while ((opt = getopt_long(argc, argv, "m:w:p:r:s:c:h", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'm':
            mode = optarg;
            break;
        case 'w':
            if (parse_int(optarg, &workers) != 0 || workers < 1 || workers > MAX_WORKERS) {
                fprintf(stderr, "Error: --workers must be between 1 and %d\n", MAX_WORKERS);
                return 1;
            }
            break;
        case 'p':
            if (parse_u64(optarg, &total) != 0 || total == 0) {
                fprintf(stderr, "Error: --points must be a positive integer\n");
                return 1;
            }
            break;
        case 'r':
            if (parse_int(optarg, &repeat) != 0 || repeat < 1 || repeat > 100) {
                fprintf(stderr, "Error: --repeat must be between 1 and 100\n");
                return 1;
            }
            break;
        case 's':
            if (parse_u64(optarg, &seed) != 0) {
                fprintf(stderr, "Error: --seed must be a non-negative integer\n");
                return 1;
            }
            set_fixed_seed(seed);
            break;
        case 'c':
            csv_path = optarg;
            break;
        case 'h':
            usage(argv[0]);
            return 0;
        default:
            usage(argv[0]);
            return 1;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "Error: unexpected argument '%s'\n", argv[optind]);
        usage(argv[0]);
        return 1;
    }
    if ((uint64_t)workers > total) {
        fprintf(stderr, "Error: more workers than points\n");
        return 1;
    }

    int rc;
    run_result_t r;

    if (strcmp(mode, "sequential") == 0) {
        rc = run_sequential(total, &r);
        if (rc == 0) print_result(&r, 0.0);
    } else if (strcmp(mode, "process") == 0) {
        rc = run_multiprocessing(total, workers, &r);
        if (rc == 0) print_result(&r, 0.0);
    } else if (strcmp(mode, "thread") == 0) {
        rc = run_multithreading(total, workers, &r);
        if (rc == 0) print_result(&r, 0.0);
    } else if (strcmp(mode, "all") == 0) {
        rc = run_all(total, workers, repeat);
    } else if (strcmp(mode, "benchmark") == 0) {
        rc = run_benchmark(total, repeat, csv_path);
    } else if (strcmp(mode, "amdahl") == 0) {
        rc = run_amdahl(total, program_start_wall, program_start_cpu);
    } else {
        fprintf(stderr, "Error: unknown mode '%s'\n", mode);
        usage(argv[0]);
        return 1;
    }

    if (rc != 0) {
        fprintf(stderr, "Run failed.\n");
        return 1;
    }
    return 0;
}
