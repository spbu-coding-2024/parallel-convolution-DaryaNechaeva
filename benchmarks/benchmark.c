#include "benchmark.h"
#include "imgio.h"
#include "pipeline.h"
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_IMAGES 64
#define TMP_PATH_LEN 128

Image *create_synthetic_image(size_t w, size_t h, int ch) {
	Image *img = malloc(sizeof(Image));
	if (!img) return NULL;
	img->width = w;
	img->height = h;
	img->channels = ch;
	size_t total = w * h * (size_t)ch;
	img->pixels = malloc(total);
	if (!img->pixels) {
		free(img);
		return NULL;
	}
	for (size_t i = 0; i < total; ++i) img->pixels[i] = (uint8_t)((i * 17 + (i / w) * 31) % 256);
	return img;
}

void free_image(Image *img) {
	if (img) {
		free(img->pixels);
		free(img);
	}
}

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

static void calc_stats(BenchStats *s) {
	s->mean = calc_mean(s->times, s->count);
	s->stddev = calc_stddev(s->times, s->count, s->mean);
	s->min = s->times[0];
	s->max = s->times[0];
	for (size_t i = 1; i < s->count; i++) {
		if (s->times[i] < s->min) s->min = s->times[i];
		if (s->times[i] > s->max) s->max = s->times[i];
	}
}

BenchStats bench_run_conv(const Image *input, Image *output, const struct Filter *filter,
						  ParallelStrategy strategy, int repeat) {
	BenchStats stats = {0};
	stats.count = ((size_t)repeat < BENCH_MAX_RUNS) ? (size_t)repeat : BENCH_MAX_RUNS;

	for (int w = 0; w < BENCH_WARMUP; w++) convolve_parallel(input, output, filter, strategy);

	for (size_t i = 0; i < stats.count; i++) {
		double t0 = bench_now();
		convolve_parallel(input, output, filter, strategy);
		stats.times[i] = (bench_now() - t0) * 1000.0;
	}
	calc_stats(&stats);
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

static int prepare_tmp_files(size_t n, size_t w, size_t h, char in_paths[][TMP_PATH_LEN],
							 char out_paths[][TMP_PATH_LEN]) {
	for (size_t i = 0; i < n; i++) {
		snprintf(in_paths[i], TMP_PATH_LEN, "/tmp/bench_pipe_in_%zu.bmp", i);
		snprintf(out_paths[i], TMP_PATH_LEN, "/tmp/bench_pipe_out_%zu.bmp", i);
		Image *img = create_synthetic_image(w, h, 3);
		if (!img) return 0;
		int ok = imgio_save(in_paths[i], img);
		free_image(img);
		if (!ok) {
			fprintf(stderr, "bench: failed to write '%s'\n", in_paths[i]);
			return 0;
		}
	}
	return 1;
}

static void cleanup_tmp_files(size_t n, char in_paths[][TMP_PATH_LEN],
							  char out_paths[][TMP_PATH_LEN]) {
	for (size_t i = 0; i < n; i++) {
		remove(in_paths[i]);
		remove(out_paths[i]);
	}
}

static double run_sequential_batch(char in_paths[][TMP_PATH_LEN], char out_paths[][TMP_PATH_LEN],
								   size_t n, const struct Filter *filter) {
	double t0 = omp_get_wtime();
	for (size_t i = 0; i < n; i++) {
		Image src;
		if (!imgio_load(in_paths[i], &src)) continue;
		Image dst = {
			.pixels = malloc(src.width * src.height * (size_t)src.channels),
			.width = src.width,
			.height = src.height,
			.channels = src.channels,
		};
		convolve_sequential(&src, &dst, filter);
		imgio_save(out_paths[i], &dst);
		free(dst.pixels);
		imgio_free(&src);
	}
	return (omp_get_wtime() - t0) * 1000.0;
}

static double run_pipeline_batch(char in_paths[][TMP_PATH_LEN], char out_paths[][TMP_PATH_LEN],
								 size_t n, const struct Filter *filter, ParallelStrategy strategy,
								 size_t n_workers) {
	char *ins[MAX_IMAGES];
	char *outs[MAX_IMAGES];
	for (size_t i = 0; i < n; i++) {
		ins[i] = in_paths[i];
		outs[i] = out_paths[i];
	}
	double t0 = omp_get_wtime();
	pipeline_run(ins, outs, n, filter, strategy, n_workers);
	return (omp_get_wtime() - t0) * 1000.0;
}

BenchStats bench_run_pipeline(size_t n_images, size_t img_w, size_t img_h,
							  const struct Filter *filter, ParallelStrategy conv_strategy,
							  size_t n_workers, const char *mode, int repeat) {
	BenchStats stats = {0};
	if (n_images > MAX_IMAGES) n_images = MAX_IMAGES;
	stats.count = ((size_t)repeat < BENCH_MAX_RUNS) ? (size_t)repeat : BENCH_MAX_RUNS;

	static char in_paths[MAX_IMAGES][TMP_PATH_LEN];
	static char out_paths[MAX_IMAGES][TMP_PATH_LEN];

	if (!prepare_tmp_files(n_images, img_w, img_h, in_paths, out_paths)) {
		fprintf(stderr, "bench: failed to prepare tmp files\n");
		return stats;
	}

	int is_pipeline = (strcmp(mode, "pipeline") == 0);
	for (size_t i = 0; i < stats.count; i++) {
		stats.times[i] = is_pipeline ? run_pipeline_batch(in_paths, out_paths, n_images, filter,
														  conv_strategy, n_workers)
									 : run_sequential_batch(in_paths, out_paths, n_images, filter);
	}

	cleanup_tmp_files(n_images, in_paths, out_paths);
	calc_stats(&stats);
	return stats;
}

void bench_print_pipeline_header(void) {
	printf("mode,n_workers,n_images,width,height,filter,conv_strategy,"
		   "mean_ms,min_ms,max_ms,stddev_ms,speedup\n");
	fflush(stdout);
}

void bench_print_pipeline_csv(const char *mode, size_t n_workers, size_t n_images, size_t img_w,
							  size_t img_h, const char *filter_name, const char *conv_strategy,
							  const BenchStats *stats, double baseline_ms) {
	double speedup = (baseline_ms > 0.0) ? baseline_ms / stats->mean : 1.0;
	printf("%s,%zu,%zu,%zu,%zu,%s,%s,%.3f,%.3f,%.3f,%.3f,%.2f\n", mode, n_workers, n_images, img_w,
		   img_h, filter_name, conv_strategy, stats->mean, stats->min, stats->max, stats->stddev,
		   speedup);
	fflush(stdout);
}
