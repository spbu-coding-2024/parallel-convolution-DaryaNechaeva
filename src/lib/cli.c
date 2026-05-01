#include "cli.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void cli_print_help(const char *prog) {
	printf("Usage: %s <input> <output> --filter <name>\n"
		   "Arguments:\n"
		   "  input    Input image (BMP/PNG/JPG)\n"
		   "  output   Output image (BMP/PNG/JPG)\n"
		   "Options:\n"
		   "  --filter <name>   Filter: identity, blur, gaussian, sharpen, edges, emboss\n"
		   "Add suffix 5/7/9 for larger kernels (e.g., emboss9)\n"
		   "  -h, --help        Show this help\n"
		   "Example:\n"
		   "  %s photo.bmp out.bmp --filter edges5 \n",
		   prog, prog);
}

int cli_parse(int argc, char *argv[], CliConfig *cfg) {
	cfg->input_path = NULL;
	cfg->output_path = NULL;
	cfg->filter_name = NULL;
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
