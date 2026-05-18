#include "pipeline.h"

#include "imgio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void msleep(int ms) {
	struct timespec ts = {.tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L};
	nanosleep(&ts, NULL);
}

static void item_free(PipelineItem *item) {
	if (!item) return;
	imgio_free(&item->src);
	free(item->dst.pixels);
	free(item);
}

static void do_read(PipelineState *ps) {
	pthread_mutex_lock(&ps->read_mutex);
	if (ps->read_cursor >= ps->file_count) {
		pthread_mutex_unlock(&ps->read_mutex);
		return;
	}
	size_t idx = ps->read_cursor++;
	pthread_mutex_unlock(&ps->read_mutex);

	PipelineItem *item = calloc(1, sizeof(*item));
	if (!item) {
		fprintf(stderr, "failed to allocate item for '%s'\n", ps->input_paths[idx]);
		pthread_mutex_lock(&ps->write_mutex);
		ps->files_written++;
		pthread_mutex_unlock(&ps->write_mutex);
		return;
	}

	if (!imgio_load(ps->input_paths[idx], &item->src)) {
		fprintf(stderr, "failed to load '%s'\n", ps->input_paths[idx]);
		free(item);
		pthread_mutex_lock(&ps->write_mutex);
		ps->files_written++;
		pthread_mutex_unlock(&ps->write_mutex);
		return;
	}

	item->output_path = ps->output_paths[idx];

	size_t dst_bytes = item->src.width * item->src.height * (size_t)item->src.channels;
	item->dst.pixels = malloc(dst_bytes);
	if (!item->dst.pixels) {
		fprintf(stderr, "failed to allocate dst buffer for '%s'\n", ps->input_paths[idx]);
		imgio_free(&item->src);
		free(item);
		pthread_mutex_lock(&ps->write_mutex);
		ps->files_written++;
		pthread_mutex_unlock(&ps->write_mutex);
		return;
	}

	item->dst.width = item->src.width;
	item->dst.height = item->src.height;
	item->dst.channels = item->src.channels;

	queue_push(&ps->conv_queue, item);
}

static void do_convolve(PipelineState *ps) {
	PipelineItem *item = queue_pop(&ps->conv_queue);
	if (!item) return;
	convolve_parallel(&item->src, &item->dst, ps->filter, ps->strategy);
	queue_push(&ps->write_queue, item);
}

static void do_write(PipelineState *ps) {
	PipelineItem *item = queue_pop(&ps->write_queue);
	if (!item) return;

	if (!imgio_save(item->output_path, &item->dst)) {
		fprintf(stderr, "failed to write '%s'\n", item->output_path);
	}

	item_free(item);

	pthread_mutex_lock(&ps->write_mutex);
	ps->files_written++;
	pthread_mutex_unlock(&ps->write_mutex);
}

static void apply_requested_role(Worker *w) {
	pthread_mutex_lock(&w->role_mutex);
	WorkerRole req = w->requested_role;
	pthread_mutex_unlock(&w->role_mutex);

	if ((int)req != -1 && req != w->role) {
		w->role = req;
		pthread_mutex_lock(&w->role_mutex);
		w->requested_role = (WorkerRole)-1;
		pthread_mutex_unlock(&w->role_mutex);
	}
}

static void *worker_thread(void *arg) {
	Worker *w = arg;
	PipelineState *ps = w->state;

	while (atomic_load(&w->running)) {
		apply_requested_role(w);

		switch (w->role) {
		case ROLE_READER: {
			pthread_mutex_lock(&ps->read_mutex);
			int has_work = (ps->read_cursor < ps->file_count);
			pthread_mutex_unlock(&ps->read_mutex);
			if (has_work) {
				do_read(ps);
			} else {
				msleep(5);
			}
			break;
		}
		case ROLE_CONVOLVER:
			do_convolve(ps);
			break;
		case ROLE_WRITER:
			do_write(ps);
			break;
		}
	}
	return NULL;
}

static size_t count_role(Worker *workers, size_t n, WorkerRole role) {
	size_t c = 0;
	for (size_t i = 0; i < n; i++) {
		pthread_mutex_lock(&workers[i].role_mutex);
		if (workers[i].role == role) {
			c++;
		}
		pthread_mutex_unlock(&workers[i].role_mutex);
	}
	return c;
}

static int reassign(Worker *workers, size_t n, WorkerRole from, WorkerRole to) {
	if (count_role(workers, n, from) <= 1) return 0;
	for (size_t i = 0; i < n; i++) {
		pthread_mutex_lock(&workers[i].role_mutex);
		if (workers[i].role == from) {
			workers[i].requested_role = to;
			pthread_mutex_unlock(&workers[i].role_mutex);
			return 1;
		}
		pthread_mutex_unlock(&workers[i].role_mutex);
	}
	return 0;
}

static void *dispatcher_thread(void *arg) {
	Dispatcher *d = arg;
	PipelineState *ps = d->state;
	const int interval_ms = 150;

	while (atomic_load(&d->running)) {
		msleep(interval_ms);

		size_t conv_count = queue_size(&ps->conv_queue);
		size_t conv_cap = ps->conv_queue.capacity;
		size_t write_count = queue_size(&ps->write_queue);
		size_t write_cap = ps->write_queue.capacity;

		pthread_mutex_lock(&ps->read_mutex);
		int reading_done = (ps->read_cursor >= ps->file_count);
		pthread_mutex_unlock(&ps->read_mutex);

		if (conv_count >= conv_cap * 3 / 4) {
			if (!reassign(d->workers, d->n_workers, ROLE_READER, ROLE_CONVOLVER))
				reassign(d->workers, d->n_workers, ROLE_WRITER, ROLE_CONVOLVER);
		} else if (write_count >= write_cap * 3 / 4) {
			if (!reassign(d->workers, d->n_workers, ROLE_CONVOLVER, ROLE_WRITER))
				reassign(d->workers, d->n_workers, ROLE_READER, ROLE_WRITER);
		} else if (reading_done && conv_count > 0) {
			reassign(d->workers, d->n_workers, ROLE_READER, ROLE_CONVOLVER);
		} else if (conv_count > 0 && write_count == 0) {
			reassign(d->workers, d->n_workers, ROLE_WRITER, ROLE_CONVOLVER);
		}
	}
	return NULL;
}

void pipeline_run(char **input_paths, char **output_paths, size_t count,
				  const struct Filter *filter, ParallelStrategy strategy, size_t n_workers) {
	if (count == 0 || n_workers <= 0) return;

	if (n_workers < 3) {
		fprintf(stderr, "Warning: n_workers=%zu is too small, replacement by 3 completed\n",
				n_workers);
		n_workers = 3;
	}

	PipelineState ps = {0};
	ps.filter = filter;
	ps.input_paths = input_paths;
	ps.output_paths = output_paths;
	ps.file_count = count;
	ps.strategy = strategy;

	queue_init(&ps.conv_queue, QUEUE_RAW_CAP);
	queue_init(&ps.write_queue, QUEUE_CONV_CAP);
	pthread_mutex_init(&ps.read_mutex, NULL);
	pthread_mutex_init(&ps.write_mutex, NULL);

	Worker *workers = calloc(n_workers, sizeof(Worker));
	if (!workers) {
		fprintf(stderr, "Error: failed to allocate workers\n");
		queue_free(&ps.conv_queue);
		queue_free(&ps.write_queue);
		pthread_mutex_destroy(&ps.read_mutex);
		pthread_mutex_destroy(&ps.write_mutex);
		return;
	}
	for (size_t i = 0; i < n_workers; i++) {
		workers[i].state = &ps;
		workers[i].running = 1;
		workers[i].requested_role = (WorkerRole)-1;
		pthread_mutex_init(&workers[i].role_mutex, NULL);

		if (i == 0) {
			workers[i].role = ROLE_READER;
		} else if (i == n_workers - 1) {
			workers[i].role = ROLE_WRITER;
		} else {
			workers[i].role = ROLE_CONVOLVER;
		}
	}

	Dispatcher disp = {.workers = workers, .n_workers = n_workers, .state = &ps};
	atomic_store(&disp.running, 1);
	if (pthread_create(&disp.thread, NULL, dispatcher_thread, &disp) != 0) {
		fprintf(stderr, "Error: failed to create dispatcher thread\n");
		free(workers);
		queue_free(&ps.conv_queue);
		queue_free(&ps.write_queue);
		pthread_mutex_destroy(&ps.read_mutex);
		pthread_mutex_destroy(&ps.write_mutex);
		return;
	}
	for (size_t i = 0; i < n_workers; i++) {
		pthread_create(&workers[i].thread, NULL, worker_thread, &workers[i]);
	}

	while (1) {
		pthread_mutex_lock(&ps.write_mutex);
		size_t done = ps.files_written;
		pthread_mutex_unlock(&ps.write_mutex);
		if (done >= count) break;
		msleep(10);
	}

	queue_stop(&ps.conv_queue);
	queue_stop(&ps.write_queue);
	for (size_t i = 0; i < n_workers; i++) {
		atomic_store(&workers[i].running, 0);
	}
	for (size_t i = 0; i < n_workers; i++) {
		pthread_join(workers[i].thread, NULL);
	}

	atomic_store(&disp.running, 0);
	pthread_join(disp.thread, NULL);

	for (size_t i = 0; i < n_workers; i++) {
		pthread_mutex_destroy(&workers[i].role_mutex);
	}
	free(workers);
	queue_free(&ps.conv_queue);
	queue_free(&ps.write_queue);
	pthread_mutex_destroy(&ps.read_mutex);
	pthread_mutex_destroy(&ps.write_mutex);

	fprintf(stderr, "done: %zu/%zu\n", ps.files_written, count);
}
