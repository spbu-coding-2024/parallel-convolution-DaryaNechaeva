#include "cli.h"
#include "conv.h"
#include "filters.h"
#include "imgio.h"
#include "pipeline.h"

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

static const struct Filter *find_filter(const char *name, struct Filter *out) {
	for (size_t i = 0; i < filter_count; ++i) {
		if (strcmp(name, filter_list[i].name) == 0) {
			*out = filter_list[i].create();
			return out;
		}
	}
	return NULL;
}

static int run_single(const CliConfig *cfg) {
	struct Filter filter;
	if (!find_filter(cfg->filter_name, &filter)) {
		fprintf(stderr, "Error: unknown filter '%s'\nAvailable:", cfg->filter_name);
		for (size_t i = 0; i < filter_count; ++i) {
			fprintf(stderr, " %s", filter_list[i].name);
		}
		fprintf(stderr, "\n");
		return 1;
	}

	Image src;
	if (!imgio_load(cfg->input_path, &src)) {
		fprintf(stderr, "Error: failed to load '%s'\n", cfg->input_path);
		return 1;
	}

	Image dst = {
		.pixels = malloc(src.width * src.height * (size_t)src.channels),
		.width = src.width,
		.height = src.height,
		.channels = src.channels,
	};
	if (!dst.pixels) {
		fprintf(stderr, "Error: out of memory\n");
		imgio_free(&src);
		return 1;
	}

	convolve_parallel(&src, &dst, &filter, cfg->strategy);

	if (!imgio_save(cfg->output_path, &dst)) {
		fprintf(stderr, "Error: failed to save '%s'\n", cfg->output_path);
		free(dst.pixels);
		imgio_free(&src);
		return 1;
	}

	printf("Done  input=%s  output=%s  filter=%s (size=%zu)  strategy=%s\n", cfg->input_path,
		   cfg->output_path, cfg->filter_name, filter.size, strategy_name(cfg->strategy));

	free(dst.pixels);
	imgio_free(&src);
	return 0;
}

static int run_pipeline(CliPipelineConfig *cfg) {
	struct Filter filter;
	if (!find_filter(cfg->filter_name, &filter)) {
		fprintf(stderr, "Error: unknown filter '%s'\nAvailable:", cfg->filter_name);
		for (size_t i = 0; i < filter_count; ++i) {
			fprintf(stderr, " %s", filter_list[i].name);
		}
		fprintf(stderr, "\n");
		free(cfg->input_paths);
		free(cfg->output_paths);
		return 1;
	}

	printf("Pipeline  files=%zu  workers=%zu  filter=%s  strategy=%s\n", cfg->file_count,
		   cfg->n_workers, cfg->filter_name, strategy_name(cfg->strategy));

	pipeline_run(cfg->input_paths, cfg->output_paths, cfg->file_count, &filter, cfg->strategy,
				 cfg->n_workers);

	free(cfg->input_paths);
	free(cfg->output_paths);
	return 0;
}

int main(int argc, char *argv[]) {
	CliArgs args;
	if (!cli_parse(argc, argv, &args)) {
		return 1;
	}

	if (args.mode == CLI_MODE_PIPELINE) {
		return run_pipeline(&args.pipeline);
	} else {
		return run_single(&args.single);
	}
}
