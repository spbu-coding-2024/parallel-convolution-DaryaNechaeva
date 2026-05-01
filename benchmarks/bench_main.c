#include "benchmark.h"
#include "filters.h"
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Image *create_synthetic_image(size_t w, size_t h, int ch) {
	Image *img = malloc(sizeof(Image));
	if (!img) return NULL;
	img->width = w;
	img->height = h;
	img->channels = ch;
	size_t total = w * h * ch;
	img->pixels = malloc(total);
	if (!img->pixels) {
		free(img);
		return NULL;
	}

	for (size_t i = 0; i < total; ++i) {
		img->pixels[i] = (uint8_t)((i * 17 + (i / w) * 31) % 256);
	}
	return img;
}

static void free_image(Image *img) {
	if (img) {
		free(img->pixels);
		free(img);
	}
}

int main(void) {
	bench_print_header();
	const size_t IMG_SIZE = 512;
	const char *FILTER_NAME = "gaussian5";
	const char *strat_names[] = {"sequential", "per_pixel", "by_rows", "by_cols", "tiles"};
	const ParallelStrategy strats[] = {STRATEGY_SEQUENTIAL, STRATEGY_PER_PIXEL, STRATEGY_BY_ROWS,
									   STRATEGY_BY_COLS, STRATEGY_TILES};
	const int threads[] = {1, 2, 4, 8};

	fprintf(stderr, "[bench] %zux%zu filter=%s\n", IMG_SIZE, IMG_SIZE, FILTER_NAME);

	struct Filter f = {0};
	int found = 0;
	for (size_t k = 0; k < filter_count; ++k) {
		if (strcmp(filter_list[k].name, FILTER_NAME) == 0) {
			f = filter_list[k].create();
			found = 1;
			break;
		}
	}
	if (!found) {
		fprintf(stderr, "Filter '%s' not found\n", FILTER_NAME);
		return 1;
	}

	Image *src = create_synthetic_image(IMG_SIZE, IMG_SIZE, 3);
	Image *dst = create_synthetic_image(IMG_SIZE, IMG_SIZE, 3);
	if (!src || !dst) {
		fprintf(stderr, "OOM\n");
		return 1;
	}

	omp_set_num_threads(1);
	BenchStats baseline_stats = bench_run_conv(src, dst, &f, STRATEGY_SEQUENTIAL, 50);
	bench_print_csv("sequential", 1, IMG_SIZE, IMG_SIZE, FILTER_NAME, &baseline_stats, 0.0);

	for (size_t st = 1; st < 5; ++st) {
		for (size_t ti = 0; ti < 4; ++ti) {
			int t = threads[ti];
			omp_set_num_threads(t);
			BenchStats stats = bench_run_conv(src, dst, &f, strats[st], 50);
			bench_print_csv(strat_names[st], t, IMG_SIZE, IMG_SIZE, FILTER_NAME, &stats,
							baseline_stats.mean);
		}
	}
	free_image(src);
	free_image(dst);

	fprintf(stderr, "[bench] Done\n");
	return 0;
}
