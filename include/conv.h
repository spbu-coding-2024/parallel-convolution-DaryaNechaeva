#pragma once

#include "filters.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
	uint8_t *pixels;
	size_t width;
	size_t height;
	int channels;
} Image;

void convolve_sequential(const Image *input, Image *output, const struct Filter *filter);
