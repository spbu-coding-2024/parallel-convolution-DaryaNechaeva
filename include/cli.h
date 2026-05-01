#pragma once
#include "conv.h"

typedef struct {
	const char *input_path;
	const char *output_path;
	const char *filter_name;
	ParallelStrategy strategy;
	int repeat;
} CliConfig;

int cli_parse(int argc, char *argv[], CliConfig *cfg);
void cli_print_help(const char *prog_name);
