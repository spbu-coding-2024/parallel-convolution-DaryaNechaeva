#include "cli.h"
#include "conv.h"
#include "filters.h"
#include "imgio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

	Image src;
	if (!imgio_load(cfg.input_path, &src)) {
		fprintf(stderr, "Error: failed to load image '%s'\n", cfg.input_path);
		return 1;
	}

	size_t total_bytes = src.width * src.height * src.channels;
	uint8_t *dst_pixels = malloc(total_bytes);
	if (!dst_pixels) {
		fprintf(stderr, "Error: out of memory\n");
		imgio_free(&src);
		return 1;
	}

	Image dst = {
		.pixels = dst_pixels, .width = src.width, .height = src.height, .channels = src.channels};

	convolve_parallel(&src, &dst, &filter, cfg.strategy);

	if (!imgio_save(cfg.output_path, &dst)) {
		fprintf(stderr, "Error: failed to save image to '%s'\n", cfg.output_path);
		free(dst_pixels);
		imgio_free(&src);
		return 1;
	}

	printf("Done input: %s, output: %s, filter: %s (size: %zu), strategy=%s\n", cfg.input_path,
		   cfg.output_path, cfg.filter_name, filter.size, strategy_name(cfg.strategy));

	free(dst_pixels);
	imgio_free(&src);
	return 0;
}
