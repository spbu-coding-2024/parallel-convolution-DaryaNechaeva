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

Image *create_synthetic_image(size_t w, size_t h, int ch);
void free_image(Image *img);

BenchStats bench_run_conv(const Image *input, Image *output, const struct Filter *filter,
						  ParallelStrategy strategy, int repeat);

void bench_print_header(void);

void bench_print_csv(const char *strategy, int threads, size_t width, size_t height,
					 const char *filter_name, const BenchStats *stats, double baseline_ms);

BenchStats bench_run_pipeline(size_t n_images, size_t img_w, size_t img_h,
							  const struct Filter *filter, ParallelStrategy conv_strategy,
							  size_t n_workers, const char *mode, int repeat);

void bench_print_pipeline_header(void);

void bench_print_pipeline_csv(const char *mode, size_t n_workers, size_t n_images, size_t img_w,
							  size_t img_h, const char *filter_name, const char *conv_strategy,
							  const BenchStats *stats, double baseline_ms);
