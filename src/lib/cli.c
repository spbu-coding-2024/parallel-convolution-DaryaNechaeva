#include "cli.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void cli_print_help(const char *prog) {
	printf("Usage: %s <input> <output> --filter <name> [--strategy <name>]\n"
		   "\n"
		   "Arguments:\n"
		   "  input              Input image (BMP/PNG/JPG)\n"
		   "  output             Output image (BMP/PNG/JPG)\n"
		   "\n"
		   "Options:\n"
		   "  --filter <name>    Filter: identity, blur, gaussian, sharpen, edges, emboss\n"
		   "                     Add suffix 5/7/9 for larger kernels (e.g. emboss9)\n"
		   "  --strategy <name>  Parallelisation strategy (default: sequential)\n"
		   "                       sequential — single-threaded\n"
		   "                       rows       — one row per task\n"
		   "                       cols       — one column per task\n"
		   "                       pixels     — one pixel per task\n"
		   "                       tiles      — 128x32 tiles\n"
		   "  -h, --help         Show this help\n"
		   "\n"
		   "Pipeline mode: %s --pipeline --help\n"
		   "\n"
		   "Example:\n"
		   "  %s photo.bmp out.bmp --filter edges5 --strategy rows\n",
		   prog, prog, prog);
}

void cli_print_pipeline_help(const char *prog) {
	printf("Usage: %s --pipeline --filter <name> [options]"
		   " <in1> <out1> [<in2> <out2> ...]\n"
		   "\n"
		   "Options:\n"
		   "  --filter <name>    Filter name (same set as single-image mode)\n"
		   "  --strategy <name>  Convolution strategy used inside each worker\n"
		   "                     (default: rows)\n"
		   "  --workers <N>      Total worker threads (default: 4, minimum: 1)\n"
		   "  -h, --help         Show this help\n"
		   "\n"
		   "Paths must be given as consecutive input/output pairs.\n"
		   "\n"
		   "Example:\n"
		   "  %s --pipeline --filter gaussian --workers 6 \\\n"
		   "     a.png a_out.png b.jpg b_out.jpg c.bmp c_out.bmp\n",
		   prog, prog);
}

static ParallelStrategy parse_strategy(const char *s) {
	if (strcmp(s, "rows") == 0) return STRATEGY_BY_ROWS;
	if (strcmp(s, "cols") == 0) return STRATEGY_BY_COLS;
	if (strcmp(s, "pixels") == 0) return STRATEGY_PER_PIXEL;
	if (strcmp(s, "tiles") == 0) return STRATEGY_TILES;
	return STRATEGY_SEQUENTIAL;
}

static int parse_single(int argc, char *argv[], CliConfig *cfg) {
	cfg->input_path = NULL;
	cfg->output_path = NULL;
	cfg->filter_name = NULL;
	cfg->strategy = STRATEGY_SEQUENTIAL;
	int pos = 0;

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			cli_print_help(argv[0]);
			return 0;
		}
		if (strcmp(argv[i], "--filter") == 0) {
			if (++i < argc) {
				cfg->filter_name = argv[i];
			} else {
				fprintf(stderr, "Error: --filter requires a value\n");
				return 0;
			}
			continue;
		}
		if (strcmp(argv[i], "--strategy") == 0) {
			if (++i < argc) {
				cfg->strategy = parse_strategy(argv[i]);
			} else {
				fprintf(stderr, "Error: --strategy requires a value\n");
				return 0;
			}
			continue;
		}
		if (pos == 0) {
			cfg->input_path = argv[i];
		} else if (pos == 1) {
			cfg->output_path = argv[i];
		} else {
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

static int parse_pipeline(int argc, char *argv[], CliPipelineConfig *cfg) {
	cfg->filter_name = NULL;
	cfg->strategy = STRATEGY_BY_ROWS;
	cfg->n_workers = 4;
	cfg->file_count = 0;
	cfg->input_paths = malloc((size_t)argc * sizeof(char *));
	cfg->output_paths = malloc((size_t)argc * sizeof(char *));
	if (!cfg->input_paths || !cfg->output_paths) {
		fprintf(stderr, "Error: out of memory\n");
		free(cfg->input_paths);
		free(cfg->output_paths);
		return 0;
	}

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			cli_print_pipeline_help(argv[0]);
			free(cfg->input_paths);
			free(cfg->output_paths);
			return 0;
		}
		if (strcmp(argv[i], "--pipeline") == 0) continue;
		if (strcmp(argv[i], "--filter") == 0) {
			if (++i < argc) {
				cfg->filter_name = argv[i];
			} else {
				fprintf(stderr, "Error: --filter requires a value\n");
				free(cfg->input_paths);
				free(cfg->output_paths);
				return 0;
			}
			continue;
		}
		if (strcmp(argv[i], "--strategy") == 0) {
			if (++i < argc)
				cfg->strategy = parse_strategy(argv[i]);
			else {
				fprintf(stderr, "Error: --strategy requires a value\n");
				free(cfg->input_paths);
				free(cfg->output_paths);
				return 0;
			}
			continue;
		}
		if (strcmp(argv[i], "--workers") == 0) {
			if (++i < argc) {
				int n = atoi(argv[i]);
				if (n < 1) {
					fprintf(stderr, "Error: --workers must be >= 1\n");
					free(cfg->input_paths);
					free(cfg->output_paths);
					return 0;
				}
				cfg->n_workers = (size_t)n;
			} else {
				fprintf(stderr, "Error: --workers requires a value\n");
				free(cfg->input_paths);
				free(cfg->output_paths);
				return 0;
			}
			continue;
		}
		if (i + 1 < argc) {
			cfg->input_paths[cfg->file_count] = argv[i];
			cfg->output_paths[cfg->file_count] = argv[i + 1];
			cfg->file_count++;
			i++;
		} else {
			fprintf(stderr, "Error: unpaired path '%s'\n", argv[i]);
			free(cfg->input_paths);
			free(cfg->output_paths);
			return 0;
		}
	}

	if (!cfg->filter_name) {
		fprintf(stderr, "Error: --filter is required\n");
		free(cfg->input_paths);
		free(cfg->output_paths);
		return 0;
	}
	if (cfg->file_count == 0) {
		fprintf(stderr, "Error: no input/output pairs provided\n");
		cli_print_pipeline_help(argv[0]);
		free(cfg->input_paths);
		free(cfg->output_paths);
		return 0;
	}
	return 1;
}

/* ── public entry point ──────────────────────────────────────────────────── */

int cli_parse(int argc, char *argv[], CliArgs *out) {
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--pipeline") == 0) {
			out->mode = CLI_MODE_PIPELINE;
			return parse_pipeline(argc, argv, &out->pipeline);
		}
	}
	out->mode = CLI_MODE_SINGLE;
	return parse_single(argc, argv, &out->single);
}
