#include "benchmark.h"
#include "filters.h"
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run_conv_bench(void) {
	const size_t IMG_SIZE = 512;
	const char *FILTER_NAME = "gaussian5";
	const char *strat_names[] = {"sequential", "per_pixel", "by_rows", "by_cols", "tiles"};
	const ParallelStrategy strats[] = {STRATEGY_SEQUENTIAL, STRATEGY_PER_PIXEL, STRATEGY_BY_ROWS,
									   STRATEGY_BY_COLS, STRATEGY_TILES};
	const int threads[] = {1, 2, 4, 8};

	fprintf(stderr, "bench conv: %zux%zu  filter=%s\n", IMG_SIZE, IMG_SIZE, FILTER_NAME);

	struct Filter f = {0};
	for (size_t k = 0; k < filter_count; ++k) {
		if (strcmp(filter_list[k].name, FILTER_NAME) == 0) {
			f = filter_list[k].create();
			break;
		}
	}

	Image *src = create_synthetic_image(IMG_SIZE, IMG_SIZE, 3);
	Image *dst = create_synthetic_image(IMG_SIZE, IMG_SIZE, 3);
	if (!src || !dst) {
		fprintf(stderr, "Out of memory\n");
		free_image(src);
		free_image(dst);
		return;
	}

	bench_print_header();

	BenchStats baseline = bench_run_conv(src, dst, &f, STRATEGY_SEQUENTIAL, 50);
	bench_print_csv("sequential", 1, IMG_SIZE, IMG_SIZE, FILTER_NAME, &baseline, 0.0);

	for (size_t st = 1; st < 5; ++st) {
		for (size_t ti = 0; ti < 4; ++ti) {
			int t = threads[ti];
			omp_set_num_threads(t);
			BenchStats stats = bench_run_conv(src, dst, &f, strats[st], 50);
			bench_print_csv(strat_names[st], t, IMG_SIZE, IMG_SIZE, FILTER_NAME, &stats,
							baseline.mean);
		}
	}

	free_image(src);
	free_image(dst);
	fprintf(stderr, "bench conv: Done\n");
}

static void run_pipeline_bench(void) {
	const size_t n_images_list[] = {10, 20};
	const size_t IMG_W = 512;
	const size_t IMG_H = 512;
	const char *FILTER_NAME = "gaussian5";
	const size_t n_workers_list[] = {3, 4, 6, 10};
	const char *strat_names[] = {"sequential", "per_pixel", "by_rows", "by_cols", "tiles"};
	const ParallelStrategy strats[] = {STRATEGY_SEQUENTIAL, STRATEGY_PER_PIXEL, STRATEGY_BY_ROWS,
									   STRATEGY_BY_COLS, STRATEGY_TILES};
	const size_t N_STRATS = sizeof(strats) / sizeof(strats[0]);
	const size_t N_WORKERS = sizeof(n_workers_list) / sizeof(n_workers_list[0]);
	const size_t N_BATCHES = sizeof(n_images_list) / sizeof(n_images_list[0]);
	const int REPEAT = 10;
	const int FIXED_INNER_THREADS = 2;

	omp_set_num_threads(FIXED_INNER_THREADS);

	struct Filter f = {0};
	for (size_t k = 0; k < filter_count; ++k) {
		if (strcmp(filter_list[k].name, FILTER_NAME) == 0) {
			f = filter_list[k].create();
			break;
		}
	}

	bench_print_pipeline_header();

	for (size_t ni = 0; ni < N_BATCHES; ni++) {
		size_t n_images = n_images_list[ni];
		fprintf(stderr, "bench pipeline: n_images=%zu  %zux%zu  filter=%s  inner_threads=%d\n",
				n_images, IMG_W, IMG_H, FILTER_NAME, FIXED_INNER_THREADS);

		BenchStats baseline = bench_run_pipeline(n_images, IMG_W, IMG_H, &f, STRATEGY_SEQUENTIAL, 1,
												 "sequential", REPEAT);
		bench_print_pipeline_csv("sequential", 1, n_images, IMG_W, IMG_H, FILTER_NAME, "sequential",
								 &baseline, 0.0);

		for (size_t wi = 0; wi < N_WORKERS; wi++) {
			size_t nw = n_workers_list[wi];
			for (size_t si = 0; si < N_STRATS; si++) {
				BenchStats stats = bench_run_pipeline(n_images, IMG_W, IMG_H, &f, strats[si], nw,
													  "pipeline", REPEAT);
				bench_print_pipeline_csv("pipeline", nw, n_images, IMG_W, IMG_H, FILTER_NAME,
										 strat_names[si], &stats, baseline.mean);
			}
		}
	}

	fprintf(stderr, "bench pipeline: Done\n");
	omp_set_num_threads(omp_get_max_threads());
}

int main(int argc, char *argv[]) {
	int do_conv = 1;
	int do_pipeline = 1;
	if (argc == 2) {
		do_conv = (strcmp(argv[1], "conv") == 0);
		do_pipeline = (strcmp(argv[1], "pipeline") == 0);
	}

	if (do_conv) run_conv_bench();
	if (do_pipeline) run_pipeline_bench();

	return 0;
}
