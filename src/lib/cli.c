#include "cli.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void cli_print_help(const char *prog) {
	printf("Usage: %s <input> <output> --filter <name> [--strategy <name>] [--repeat=N]\n"
		   "Arguments:\n"
		   "  input    Input image (BMP/PNG/JPG)\n"
		   "  output   Output image (BMP/PNG/JPG)\n"
		   "Options:\n"
		   "  --filter <name>   Filter: identity, blur, gaussian, sharpen, edges, emboss\n"
		   "Add suffix 5/7/9 for larger kernels (e.g., emboss9)\n"
		   "  --strategy <name>  Parallelisation strategy (default: sequential)\n"
		   "                       sequential  — single-threaded\n"
		   "                       rows        — one row per task\n"
		   "                       cols        — one column per task\n"
		   "                       pixels      — one pixel per task\n"
		   "                       tiles       — 128×32 tiles\n"
		   "  --repeat=N         Repeat convolution N times and report average time\n"
		   "  -h, --help        Show this help\n"
		   "Example:\n"
		   "  %s photo.bmp out.bmp --filter edges5 --strategy rows\n",
		   prog, prog);
}

static ParallelStrategy parse_strategy(const char *s) {
	if (strcmp(s, "rows") == 0) return STRATEGY_BY_ROWS;
	if (strcmp(s, "cols") == 0) return STRATEGY_BY_COLS;
	if (strcmp(s, "pixels") == 0) return STRATEGY_PER_PIXEL;
	if (strcmp(s, "tiles") == 0) return STRATEGY_TILES;
	return STRATEGY_SEQUENTIAL;
}

int cli_parse(int argc, char *argv[], CliConfig *cfg) {
	cfg->input_path = NULL;
	cfg->output_path = NULL;
	cfg->filter_name = NULL;
	cfg->strategy = STRATEGY_SEQUENTIAL;
	cfg->repeat = 1;
	int pos = 0;

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			cli_print_help(argv[0]);
			return 0;
		}
		if (strcmp(argv[i], "--filter") == 0) {
			if (++i < argc)
				cfg->filter_name = argv[i];
			else {
				fprintf(stderr, "Error: --filter requires a value\n");
				return 0;
			}
			continue;
		}
		if (strcmp(argv[i], "--strategy") == 0) {
			if (++i < argc)
				cfg->strategy = parse_strategy(argv[i]);
			else {
				fprintf(stderr, "Error: --strategy requires a value\n");
				return 0;
			}
			continue;
		}
		if (strcmp(argv[i], "--repeat") == 0) {
			if (++i < argc) {
				cfg->repeat = atoi(argv[i]);
				if (cfg->repeat < 1) cfg->repeat = 1;
			} else {
				fprintf(stderr, "Error: --repeat requires a value\n");
				return 0;
			}
			continue;
		}
		if (pos == 0)
			cfg->input_path = argv[i];
		else if (pos == 1)
			cfg->output_path = argv[i];
		else {
			fprintf(stderr, "Error: too many positional arguments\n");
			return 0;
		}
		pos++;
	}

	if (!cfg->input_path || !cfg->output_path || !cfg->filter_name) {
		fprintf(stderr, "Error: missing required arguments\n");
		cli_print_help(argv[0]);
		return 0;
	}
	return 1;
}
