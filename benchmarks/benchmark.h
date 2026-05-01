#pragma once

#include "conv.h"
#include <stddef.h>

#define BENCH_WARMUP 5
#define BENCH_MAX_RUNS 50

typedef struct {
	double times[BENCH_MAX_RUNS]; // Individual run times in milliseconds
	size_t count;				  // Actual number of runs performed
	double mean;				  // Average time (ms)
	double min;					  // Minimum time (ms)
	double max;					  // Maximum time (ms)
	double stddev;				  // Standard deviation (ms)
} BenchStats;

double bench_now(void);

BenchStats bench_run_conv(const Image *input, Image *output, const struct Filter *filter,
						  ParallelStrategy strategy, int repeat);

void bench_print_header(void);

void bench_print_csv(const char *strategy, int threads, size_t width, size_t height,
					 const char *filter_name, const BenchStats *stats, double baseline_ms);
