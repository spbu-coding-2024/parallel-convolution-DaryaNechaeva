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
