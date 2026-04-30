#include "conv.h"
#include <stddef.h>
#include <stdint.h>

#define PIXEL_MIN 0
#define PIXEL_MAX 255
#define ROUNDING_OFFSET 0.5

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
