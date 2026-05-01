#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "cli.h"
#include "conv.h"
#include "filters.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_EXT_LEN 16
#define DEFAULT_JPEG_QUALITY 95

static const char *get_extension(const char *path) {
	if (!path) return "";
	const char *dot = strrchr(path, '.');
	if (!dot || dot[1] == '\0') return "";
	return dot + 1;
}

static int write_image(const char *path, int w, int h, int channels, const uint8_t *pixels) {
	const char *ext = get_extension(path);
	int result = 0;
	char ext_lower[MAX_EXT_LEN] = {0};
	for (int i = 0; ext[i] && i < (MAX_EXT_LEN - 1); i++) {
		ext_lower[i] = tolower((unsigned char)ext[i]);
	}
	if (strcmp(ext_lower, "png") == 0) {
		result = stbi_write_png(path, w, h, channels, pixels, 0);
	} else if (strcmp(ext_lower, "jpg") == 0 || strcmp(ext_lower, "jpeg") == 0) {
		result = stbi_write_jpg(path, w, h, channels, pixels, DEFAULT_JPEG_QUALITY);
	} else if (strcmp(ext_lower, "bmp") == 0) {
		result = stbi_write_bmp(path, w, h, channels, pixels);
	} else {
		fprintf(stderr, "Warning: unsupported extension '.%s', saving as BMP\n", ext);
		result = stbi_write_bmp(path, w, h, channels, pixels);
	}
	return result;
}

static const char *strategy_name(ParallelStrategy s) {
	switch (s) {
	case STRATEGY_BY_ROWS:
		return "rows";
	case STRATEGY_BY_COLS:
		return "cols";
	case STRATEGY_PER_PIXEL:
		return "pixels";
	case STRATEGY_TILES:
		return "tiles";
	default:
		return "sequential";
	}
}

int main(int argc, char *argv[]) {
	int repeat = 1;
	for (int i = 1; i < argc; ++i) {
		if (strncmp(argv[i], "--repeat=", 9) == 0) {
			repeat = atoi(argv[i] + 9);
			if (repeat < 1) repeat = 1;
			for (int j = i; j < argc - 1; ++j) argv[j] = argv[j + 1];
			argc--;
			i--;
		}
	}

	CliConfig cfg;
	if (cli_parse(argc, argv, &cfg) != 1) {
		return 1;
	}

	struct Filter filter;
	int filter_found = 0;
	for (size_t i = 0; i < filter_count; ++i) {
		if (strcmp(cfg.filter_name, filter_list[i].name) == 0) {
			filter = filter_list[i].create();
			filter_found = 1;
			break;
		}
	}
	if (!filter_found) {
		fprintf(stderr, "Error: unknown filter '%s'\n", cfg.filter_name);
		fprintf(stderr, "Available:");
		for (size_t i = 0; i < filter_count; ++i) {
			fprintf(stderr, " %s", filter_list[i].name);
		}
		fprintf(stderr, "\n");
		return 1;
	}
	int w = 0, h = 0, ch = 0;
	uint8_t *src_pixels = stbi_load(cfg.input_path, &w, &h, &ch, 3);
	if (!src_pixels) {
		fprintf(stderr, "Error: failed to load image '%s'\n", cfg.input_path);
		return 1;
	}
	Image src = {.pixels = src_pixels, .width = (size_t)w, .height = (size_t)h, .channels = ch};

	size_t total_bytes = (size_t)w * h * src.channels;
	uint8_t *dst_pixels = malloc(total_bytes);
	if (!dst_pixels) {
		fprintf(stderr, "Error: out of memory\n");
		stbi_image_free(src_pixels);
		return 1;
	}
	Image dst = {
		.pixels = dst_pixels, .width = (size_t)w, .height = (size_t)h, .channels = src.channels};

	struct timespec t0, t1;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	for (int r = 0; r < repeat; r++) convolve_parallel(&src, &dst, &filter, cfg.strategy);
	clock_gettime(CLOCK_MONOTONIC, &t1);
	double elapsed_ms =
		((t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1e6) / repeat;
	printf("TIME_MS: %.3f\n", elapsed_ms);

	if (write_image(cfg.output_path, w, h, dst.channels, dst.pixels) == 0) {
		fprintf(stderr, "Error: failed to save image to '%s'\n", cfg.output_path);
		free(dst_pixels);
		stbi_image_free(src_pixels);
		return 1;
	}
	printf("Done input: %s, output: %s, filter: %s (size: %zu)\n", cfg.input_path, cfg.output_path,
		   cfg.filter_name, filter.size);

	free(dst_pixels);
	stbi_image_free(src_pixels);
	return 0;
}
