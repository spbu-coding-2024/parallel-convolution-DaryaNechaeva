#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <cmocka.h>

#include "conv.h"
#include "filters.h"
#include "imgio.h"
#include "pipeline.h"
#include "stb_image.h"

static Image *make_img(size_t w, size_t h, int ch, uint8_t fill) {
	Image *img = malloc(sizeof(Image));
	img->width = w;
	img->height = h;
	img->channels = ch;
	img->pixels = malloc(w * h * ch);
	memset(img->pixels, fill, w * h * ch);
	return img;
}

static Image *rand_img(size_t w, size_t h, int ch, unsigned seed) {
	Image *img = make_img(w, h, ch, 0);
	srand(seed);
	for (size_t i = 0; i < w * h * ch; i++) img->pixels[i] = (uint8_t)rand();
	return img;
}

static void free_img(Image *img) {
	if (img) {
		free(img->pixels);
		free(img);
	}
}

static bool img_equal(const Image *a, const Image *b) {
	if (!a || !b || a->width != b->width || a->height != b->height || a->channels != b->channels)
		return false;
	return memcmp(a->pixels, b->pixels, a->width * a->height * a->channels) == 0;
}

static struct Filter compose_filters(const struct Filter *a, const struct Filter *b) {
	size_t new_sz = a->size + b->size - 1;
	double *data = calloc(new_sz * new_sz, sizeof(double));
	for (size_t ay = 0; ay < a->size; ay++)
		for (size_t ax = 0; ax < a->size; ax++)
			for (size_t by = 0; by < b->size; by++)
				for (size_t bx = 0; bx < b->size; bx++)
					data[(ay + by) * new_sz + (ax + bx)] +=
						a->data[ay * a->size + ax] * b->data[by * b->size + bx];
	return (struct Filter){new_sz, data, a->factor * b->factor, 0.0};
}

static struct Filter pad_filter(const struct Filter *src, size_t new_sz) {
	double *data = calloc(new_sz * new_sz, sizeof(double));
	size_t off = (new_sz - src->size) / 2;
	for (size_t y = 0; y < src->size; y++)
		for (size_t x = 0; x < src->size; x++)
			data[(y + off) * new_sz + (x + off)] = src->data[y * src->size + x];
	return (struct Filter){new_sz, data, src->factor, src->bias};
}

static void test_tiny_manual_calc(void **state) {
	(void)state;

	uint8_t input[] = {10, 20, 30, 40, 50, 60, 70, 80, 90};
	uint8_t expected_left[] = {20, 30, 10, 50, 60, 40, 80, 90, 70};
	double kernel_shift_left[9] = {0, 0, 0, 0, 0, 1, 0, 0, 0};
	struct Filter f_left = {.size = 3, .data = kernel_shift_left, .factor = 1.0, .bias = 0.0};

	Image src = {.pixels = input, .width = 3, .height = 3, .channels = 1};
	uint8_t out[9];
	Image dst = {.pixels = out, .width = 3, .height = 3, .channels = 1};

	convolve_sequential(&src, &dst, &f_left);
	assert_memory_equal(out, expected_left, 9);

	uint8_t expected_right[] = {30, 10, 20, 60, 40, 50, 90, 70, 80};
	double kernel_shift_right[9] = {0, 0, 0, 1, 0, 0, 0, 0, 0};
	struct Filter f_right = {.size = 3, .data = kernel_shift_right, .factor = 1.0, .bias = 0.0};

	convolve_sequential(&src, &dst, &f_right);
	assert_memory_equal(out, expected_right, 9);
}

static void test_property_identity(void **state) {
	(void)state;
	Image *src = rand_img(128, 96, 3, 42);
	Image *dst = make_img(128, 96, 3, 0);
	struct Filter id = filter_identity();
	convolve_sequential(src, dst, &id);
	assert_true(img_equal(src, dst));
	free_img(src);
	free_img(dst);
}

static void test_property_zero_factor(void **state) {
	(void)state;
	Image *src = rand_img(64, 64, 3, 123);
	Image *dst = make_img(64, 64, 3, 255);
	double dummy[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
	struct Filter f = {.size = 3, .data = dummy, .factor = 0.0, .bias = 0.0};
	convolve_sequential(src, dst, &f);
	for (size_t i = 0; i < dst->width * dst->height * dst->channels; i++)
		assert_int_equal(dst->pixels[i], 0);
	free_img(src);
	free_img(dst);
}

static void test_property_composition(void **state) {
	(void)state;

	double sl_data[9] = {0, 0, 0, 0, 0, 1, 0, 0, 0};
	double sr_data[9] = {0, 0, 0, 1, 0, 0, 0, 0, 0};

	struct Filter shift_left = {.size = 3, .data = sl_data, .factor = 1.0, .bias = 0.0};
	struct Filter shift_right = {.size = 3, .data = sr_data, .factor = 1.0, .bias = 0.0};

	struct Filter comp_ll = compose_filters(&shift_left, &shift_left);
	struct Filter comp_rl = compose_filters(&shift_right, &shift_left);

	Image *src = rand_img(80, 60, 3, 777);

	Image *tmp = make_img(80, 60, 3, 0);
	Image *two_sl = make_img(80, 60, 3, 0);
	Image *one_ll = make_img(80, 60, 3, 0);

	convolve_sequential(src, tmp, &shift_left);
	convolve_sequential(tmp, two_sl, &shift_left);
	convolve_sequential(src, one_ll, &comp_ll);
	assert_true(img_equal(two_sl, one_ll));

	Image *two_rl = make_img(80, 60, 3, 0);
	Image *one_id = make_img(80, 60, 3, 0);

	convolve_sequential(src, tmp, &shift_left);
	convolve_sequential(tmp, two_rl, &shift_right);
	convolve_sequential(src, one_id, &comp_rl);
	assert_true(img_equal(two_rl, one_id));
	assert_true(img_equal(two_rl, src));

	free(comp_ll.data);
	free(comp_rl.data);
	free_img(src);
	free_img(tmp);
	free_img(two_sl);
	free_img(one_ll);
	free_img(two_rl);
	free_img(one_id);
}

static void test_property_shift_inverse(void **state) {
	(void)state;
	double right[9] = {0, 0, 0, 0, 0, 1, 0, 0, 0};
	double left[9] = {0, 0, 0, 1, 0, 0, 0, 0, 0};
	struct Filter sr = {.size = 3, .data = right, .factor = 1.0, .bias = 0.0};
	struct Filter sl = {.size = 3, .data = left, .factor = 1.0, .bias = 0.0};

	Image *src = rand_img(32, 32, 3, 999);
	Image *tmp = make_img(32, 32, 3, 0);
	Image *res = make_img(32, 32, 3, 0);

	convolve_sequential(src, tmp, &sr);
	convolve_sequential(tmp, res, &sl);
	assert_true(img_equal(src, res));

	free_img(src);
	free_img(tmp);
	free_img(res);
}

static void test_property_zero_padding(void **state) {
	(void)state;
	struct Filter f3 = filter_blur();
	struct Filter f5 = pad_filter(&f3, 5);

	Image *src = rand_img(50, 40, 3, 4242);
	Image *dst3 = make_img(50, 40, 3, 0);
	Image *dst5 = make_img(50, 40, 3, 0);

	convolve_sequential(src, dst3, &f3);
	convolve_sequential(src, dst5, &f5);
	assert_true(img_equal(dst3, dst5));

	free(f5.data);
	free_img(src);
	free_img(dst3);
	free_img(dst5);
}

static void test_property_various_sizes(void **state) {
	(void)state;

	const size_t widths[] = {1, 2, 3, 7, 15, 16, 17, 63, 64, 65, 100, 256};
	const size_t heights[] = {1, 2, 3, 7, 15, 16, 17, 63, 64, 65, 100, 200};
	const size_t n = sizeof(widths) / sizeof(widths[0]);

	for (size_t i = 0; i < n; i++) {
		size_t w = widths[i], h = heights[i];
		Image *src = rand_img(w, h, 3, (unsigned)(i * 1234 + 5678));
		Image *dst = make_img(w, h, 3, 0);
		struct Filter id = filter_identity();
		convolve_sequential(src, dst, &id);
		assert_true(img_equal(src, dst));
		free_img(src);
		free_img(dst);
	}
}

static void test_parallel_vs_sequential(void **state) {
	(void)state;
	srand((unsigned)time(NULL));
	size_t idx = rand() % filter_count;
	struct Filter f = filter_list[idx].create();

	size_t w = 100 + (rand() % 300);
	size_t h = 80 + (rand() % 300);
	Image *src = rand_img(w, h, 3, (unsigned)time(NULL));
	Image *ref = make_img(w, h, 3, 0);

	convolve_sequential(src, ref, &f);

	ParallelStrategy strategies[] = {STRATEGY_PER_PIXEL, STRATEGY_BY_ROWS, STRATEGY_BY_COLS,
									 STRATEGY_TILES};

	for (int i = 0; i < 4; i++) {
		Image *dst = make_img(w, h, 3, 0);
		convolve_parallel(src, dst, &f, strategies[i]);
		assert_true(img_equal(ref, dst));
		free_img(dst);
	}

	free_img(src);
	free_img(ref);
}

static void test_parallel_all_filters_deterministic(void **state) {
	(void)state;
	ParallelStrategy strategies[] = {STRATEGY_PER_PIXEL, STRATEGY_BY_ROWS, STRATEGY_BY_COLS,
									 STRATEGY_TILES};

	for (size_t fi = 0; fi < filter_count; fi++) {
		struct Filter f = filter_list[fi].create();
		Image *src = rand_img(64, 48, 3, (unsigned)(fi * 31 + 17));
		Image *ref = make_img(64, 48, 3, 0);
		convolve_sequential(src, ref, &f);

		for (int si = 0; si < 4; si++) {
			Image *dst = make_img(64, 48, 3, 0);
			convolve_parallel(src, dst, &f, strategies[si]);
			if (!img_equal(ref, dst)) {
				fprintf(stderr, "FAIL: filter '%s', strategy %d\n", filter_list[fi].name,
						strategies[si]);
			}
			assert_true(img_equal(ref, dst));
			free_img(dst);
		}
		free_img(src);
		free_img(ref);
	}
}

static void test_pipeline_correctness(void **state) {
	(void)state;

	const size_t n_files = 5;
	const size_t worker_counts[] = {3, 4, 8};
	const size_t n_workers_tests = sizeof(worker_counts) / sizeof(worker_counts[0]);

	struct Filter filter = filter_gaussian5();
	ParallelStrategy strategy = STRATEGY_BY_ROWS;

	char *in_paths[n_files];
	char *out_paths[n_files];
	Image *refs[n_files];

	for (size_t i = 0; i < n_files; i++) {
		Image *src = rand_img(64 + i * 16, 48 + i * 16, 3, (unsigned)(i * 777 + 13));
		Image *ref = make_img(src->width, src->height, src->channels, 0);
		convolve_sequential(src, ref, &filter);
		refs[i] = ref;
		char buf[64];
		snprintf(buf, sizeof(buf), "/tmp/pipeline_test_in_%zu.bmp", i);
		in_paths[i] = malloc(strlen(buf) + 1);
		if (in_paths[i]) strcpy(in_paths[i], buf);

		imgio_save(in_paths[i], src);

		snprintf(buf, sizeof(buf), "/tmp/pipeline_test_out_%zu.bmp", i);
		out_paths[i] = malloc(strlen(buf) + 1);
		if (out_paths[i]) strcpy(out_paths[i], buf);
		free_img(src);
	}

	for (size_t w = 0; w < n_workers_tests; w++) {
		fprintf(stderr, "[TEST] Pipeline correctness with %zu workers...\n", worker_counts[w]);

		pipeline_run(in_paths, out_paths, n_files, &filter, strategy, worker_counts[w]);

		for (size_t i = 0; i < n_files; i++) {
			Image *out = make_img(refs[i]->width, refs[i]->height, refs[i]->channels, 0);
			assert_true(imgio_load(out_paths[i], out));
			assert_true(img_equal(refs[i], out));
			free_img(out);
		}
	}
	for (size_t i = 0; i < n_files; i++) {
		unlink(in_paths[i]);
		unlink(out_paths[i]);
		free(in_paths[i]);
		free(out_paths[i]);
		free_img(refs[i]);
	}
}

int main(void) {
	const struct CMUnitTest tests[] = {cmocka_unit_test(test_tiny_manual_calc),
									   cmocka_unit_test(test_property_identity),
									   cmocka_unit_test(test_property_zero_factor),
									   cmocka_unit_test(test_property_composition),
									   cmocka_unit_test(test_property_shift_inverse),
									   cmocka_unit_test(test_property_zero_padding),
									   cmocka_unit_test(test_property_various_sizes),
									   cmocka_unit_test(test_parallel_vs_sequential),
									   cmocka_unit_test(test_parallel_all_filters_deterministic),
									   cmocka_unit_test(test_pipeline_correctness)};
	return cmocka_run_group_tests(tests, NULL, NULL);
}
