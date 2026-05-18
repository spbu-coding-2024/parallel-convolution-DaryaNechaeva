#pragma once

#include "conv.h"
#include "filters.h"
#include "queue.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#define QUEUE_RAW_CAP 8
#define QUEUE_CONV_CAP 8
#define DISPATCHER_INTERVAL_MS 150

typedef struct {
	char *output_path;
	Image src;
	Image dst;
} PipelineItem;

typedef enum {
	ROLE_READER,
	ROLE_CONVOLVER,
	ROLE_WRITER,
} WorkerRole;

typedef struct {
	Queue conv_queue;
	Queue write_queue;
	const struct Filter *filter;
	char **input_paths;
	char **output_paths;
	size_t file_count;
	size_t read_cursor;
	pthread_mutex_t read_mutex;
	size_t files_written;
	pthread_mutex_t write_mutex;
	ParallelStrategy strategy;
} PipelineState;

typedef struct {
	WorkerRole role;
	WorkerRole requested_role;
	pthread_mutex_t role_mutex;
	PipelineState *state;
	pthread_t thread;
	atomic_size_t running;
} Worker;

typedef struct {
	Worker *workers;
	size_t n_workers;
	PipelineState *state;
	pthread_t thread;
	atomic_size_t running;
} Dispatcher;

void pipeline_run(char **input_paths, char **output_paths, size_t count,
				  const struct Filter *filter, ParallelStrategy strategy, size_t n_workers);
