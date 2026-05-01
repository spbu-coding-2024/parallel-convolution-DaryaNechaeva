#include "conv.h"
#include <stddef.h>
#include <stdint.h>

#define PIXEL_MIN 0
#define PIXEL_MAX 255
#define ROUNDING_OFFSET 0.5
#define TILE_HEIGHT 32
#define TILE_WIDTH 128

void convolve_sequential(const Image *input, Image *output, const struct Filter *filter) {
	const int radius = (int)(filter->size / 2);
	const double factor = filter->factor;
	const double bias = filter->bias;
	const double *kernel = filter->data;

	const size_t width = input->width;
	const size_t height = input->height;
	const int channels = input->channels;
	const size_t stride = width * channels;

	for (size_t y = 0; y < height; ++y) {
		for (size_t x = 0; x < width; ++x) {
			for (int c = 0; c < channels; ++c) {
				double acc = 0.0;
				for (int fy = 0; fy < (int)filter->size; ++fy) {
					for (int fx = 0; fx < (int)filter->size; ++fx) {
						int sy = (int)y + fy - radius;
						int sx = (int)x + fx - radius;
						sy %= (int)height;
						if (sy < 0) sy += (int)height;
						sx %= (int)width;
						if (sx < 0) sx += (int)width;
						double pixel =
							input->pixels[(size_t)sy * stride + (size_t)sx * channels + (size_t)c];
						acc += kernel[fy * filter->size + fx] * pixel;
					}
				}
				double value = acc * factor + bias;
				if (value < PIXEL_MIN) value = PIXEL_MIN;
				if (value > PIXEL_MAX) value = PIXEL_MAX;
				output->pixels[y * stride + x * channels + c] = (uint8_t)(value + ROUNDING_OFFSET);
			}
		}
	}
}

static inline int wrap(int v, int size) {
	int r = v % size;
	return r < 0 ? r + size : r;
}

static inline size_t min_sz(size_t a, size_t b) { return a < b ? a : b; }

static void compute_pixel(const Image *input, Image *output, size_t x, size_t y,
						  const struct Filter *filter, int radius) {
	const int ch = input->channels;
	const size_t stride = input->width * (size_t)ch;
	const size_t ksize = filter->size;

	for (int c = 0; c < ch; ++c) {
		double acc = 0.0;
		for (int fy = 0; fy < (int)ksize; ++fy) {
			for (int fx = 0; fx < (int)ksize; ++fx) {
				int sx = wrap((int)x + fx - radius, (int)input->width);
				int sy = wrap((int)y + fy - radius, (int)input->height);
				acc += filter->data[fy * ksize + fx] *
					   input->pixels[(size_t)sy * stride + (size_t)sx * (size_t)ch + (size_t)c];
			}
		}
		double val = acc * filter->factor + filter->bias;
		if (val < PIXEL_MIN) val = PIXEL_MIN;
		if (val > PIXEL_MAX) val = PIXEL_MAX;
		output->pixels[y * stride + x * (size_t)ch + (size_t)c] = (uint8_t)(val + ROUNDING_OFFSET);
	}
}

static void parallel_by_rows(const Image *input, Image *output, const struct Filter *filter,
							 int radius) {
#pragma omp parallel for schedule(static)
	for (size_t y = 0; y < input->height; ++y)
		for (size_t x = 0; x < input->width; ++x)
			compute_pixel(input, output, x, y, filter, radius);
}

static void parallel_by_cols(const Image *input, Image *output, const struct Filter *filter,
							 int radius) {
#pragma omp parallel for schedule(static)
	for (size_t x = 0; x < input->width; ++x)
		for (size_t y = 0; y < input->height; ++y)
			compute_pixel(input, output, x, y, filter, radius);
}

static void parallel_per_pixel(const Image *input, Image *output, const struct Filter *filter,
							   int radius) {
	const size_t total = input->width * input->height;
#pragma omp parallel for schedule(static)
	for (size_t idx = 0; idx < total; ++idx)
		compute_pixel(input, output, idx % input->width, idx / input->width, filter, radius);
}

static void parallel_tiles(const Image *input, Image *output, const struct Filter *filter,
						   int radius) {
	const size_t W = input->width;
	const size_t H = input->height;
	const size_t ntiles_x = (W + TILE_WIDTH - 1) / TILE_WIDTH;
	const size_t ntiles_y = (H + TILE_HEIGHT - 1) / TILE_HEIGHT;
	const size_t ntiles = ntiles_x * ntiles_y;

#pragma omp parallel for schedule(static)
	for (size_t t = 0; t < ntiles; ++t) {
		size_t tx = t % ntiles_x;
		size_t ty = t / ntiles_x;
		size_t x0 = tx * TILE_WIDTH, x1 = min_sz(x0 + TILE_WIDTH, W);
		size_t y0 = ty * TILE_HEIGHT, y1 = min_sz(y0 + TILE_HEIGHT, H);
		for (size_t y = y0; y < y1; ++y)
			for (size_t x = x0; x < x1; ++x) compute_pixel(input, output, x, y, filter, radius);
	}
}

void convolve_parallel(const Image *input, Image *output, const struct Filter *filter,
					   ParallelStrategy strategy) {
	const int radius = (int)(filter->size / 2);
	switch (strategy) {
	case STRATEGY_BY_ROWS:
		parallel_by_rows(input, output, filter, radius);
		break;
	case STRATEGY_BY_COLS:
		parallel_by_cols(input, output, filter, radius);
		break;
	case STRATEGY_PER_PIXEL:
		parallel_per_pixel(input, output, filter, radius);
		break;
	case STRATEGY_TILES:
		parallel_tiles(input, output, filter, radius);
		break;
	case STRATEGY_SEQUENTIAL:
	default:
		convolve_sequential(input, output, filter);
		break;
	}
}
