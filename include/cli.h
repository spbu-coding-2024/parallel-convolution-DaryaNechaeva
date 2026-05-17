#pragma once
#include "conv.h"

typedef struct {
	const char *input_path;
	const char *output_path;
	const char *filter_name;
	ParallelStrategy strategy;
} CliConfig;

typedef struct {
	char **input_paths;
	char **output_paths;
	size_t file_count;
	const char *filter_name;
	ParallelStrategy strategy;
	size_t n_workers;
} CliPipelineConfig;

typedef enum {
	CLI_MODE_SINGLE,
	CLI_MODE_PIPELINE,
} CliMode;

typedef struct {
	CliMode mode;
	union {
		CliConfig single;
		CliPipelineConfig pipeline;
	};
} CliArgs;

int cli_parse(int argc, char *argv[], CliArgs *out);
void cli_print_help(const char *prog_name);
