#include "benchmark.h"
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

double bench_now(void) { return omp_get_wtime(); }

static double calc_mean(const double *arr, size_t n) {
	if (n == 0) return 0.0;
	double sum = 0.0;
	for (size_t i = 0; i < n; i++) sum += arr[i];
	return sum / (double)n;
}

static double calc_stddev(const double *arr, size_t n, double mean) {
	if (n <= 1) return 0.0;
	double variance = 0.0;
	for (size_t i = 0; i < n; i++) {
		double diff = arr[i] - mean;
		variance += diff * diff;
	}
	return sqrt(variance / (double)n);
}

BenchStats bench_run_conv(const Image *input, Image *output, const struct Filter *filter,
						  ParallelStrategy strategy, int repeat) {
	BenchStats stats = {0};
	stats.count = (repeat < BENCH_MAX_RUNS) ? (size_t)repeat : BENCH_MAX_RUNS;

	for (int w = 0; w < BENCH_WARMUP; w++) {
		convolve_parallel(input, output, filter, strategy);
	}

	for (size_t i = 0; i < stats.count; i++) {
		double t0 = bench_now();
		convolve_parallel(input, output, filter, strategy);
		double t1 = bench_now();
		stats.times[i] = (t1 - t0) * 1000.0;
	}

	stats.mean = calc_mean(stats.times, stats.count);
	stats.stddev = calc_stddev(stats.times, stats.count, stats.mean);

	stats.min = stats.times[0];
	stats.max = stats.times[0];
	for (size_t i = 1; i < stats.count; i++) {
		if (stats.times[i] < stats.min) stats.min = stats.times[i];
		if (stats.times[i] > stats.max) stats.max = stats.times[i];
	}

	return stats;
}

void bench_print_header(void) {
	printf("strategy,threads,width,height,filter,mean_ms,min_ms,max_ms,stddev_ms,speedup\n");
	fflush(stdout);
}

void bench_print_csv(const char *strategy, int threads, size_t width, size_t height,
					 const char *filter_name, const BenchStats *stats, double baseline_ms) {
	double speedup = (baseline_ms > 0.0) ? (baseline_ms / stats->mean) : 1.0;
	printf("%s,%d,%zu,%zu,%s,%.3f,%.3f,%.3f,%.3f,%.2f\n", strategy, threads, width, height,
		   filter_name, stats->mean, stats->min, stats->max, stats->stddev, speedup);
	fflush(stdout);
}
