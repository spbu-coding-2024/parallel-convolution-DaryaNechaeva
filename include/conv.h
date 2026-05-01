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

typedef enum {
	STRATEGY_SEQUENTIAL,
	STRATEGY_BY_ROWS,
	STRATEGY_BY_COLS,
	STRATEGY_PER_PIXEL,
	STRATEGY_TILES,
} ParallelStrategy;

void convolve_sequential(const Image *input, Image *output, const struct Filter *filter);

void convolve_parallel(const Image *input, Image *output, const struct Filter *filter,
					   ParallelStrategy strategy);
