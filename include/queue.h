#pragma once

#include <pthread.h>
#include <stddef.h>

typedef struct {
	void **ring_buffer;
	size_t capacity;
	size_t head;
	size_t tail;
	size_t count;

	pthread_mutex_t mutex;
	pthread_cond_t not_full;
	pthread_cond_t not_empty;

	int done;
} Queue;

int queue_init(Queue *queue, size_t capacity);

void queue_free(Queue *queue);

void queue_push(Queue *queue, void *item);

void *queue_pop(Queue *queue);

void queue_stop(Queue *queue);

size_t queue_size(Queue *queue);
