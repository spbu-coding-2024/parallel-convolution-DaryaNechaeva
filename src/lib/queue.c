#include "queue.h"
#include <stdlib.h>

int queue_init(Queue *queue, size_t capacity) {
	queue->ring_buffer = malloc(capacity * sizeof(void *));
	if (!queue->ring_buffer) {
		return -1;
	}
	queue->capacity = capacity;
	queue->head = 0;
	queue->tail = 0;
	queue->count = 0;
	queue->done = 0;
	pthread_mutex_init(&queue->mutex, NULL);
	pthread_cond_init(&queue->not_full, NULL);
	pthread_cond_init(&queue->not_empty, NULL);
	return 0;
}

void queue_free(Queue *queue) {
	free(queue->ring_buffer);
	pthread_cond_destroy(&queue->not_empty);
	pthread_cond_destroy(&queue->not_full);
	pthread_mutex_destroy(&queue->mutex);
}

void queue_push(Queue *queue, void *item) {
	pthread_mutex_lock(&queue->mutex);
	while (queue->count == queue->capacity && !queue->done) {
		pthread_cond_wait(&queue->not_full, &queue->mutex);
	}
	if (!queue->done) {
		queue->ring_buffer[queue->tail] = item;
		queue->tail = (queue->tail + 1) % queue->capacity;
		queue->count++;
		pthread_cond_signal(&queue->not_empty);
	}
	pthread_mutex_unlock(&queue->mutex);
}

void *queue_pop(Queue *queue) {
	pthread_mutex_lock(&queue->mutex);
	while (queue->count == 0 && !queue->done) {
		pthread_cond_wait(&queue->not_empty, &queue->mutex);
	}
	if (queue->count == 0) {
		pthread_mutex_unlock(&queue->mutex);
		return NULL;
	}
	void *item = queue->ring_buffer[queue->head];
	queue->head = (queue->head + 1) % queue->capacity;
	queue->count--;
	pthread_cond_signal(&queue->not_full);
	pthread_mutex_unlock(&queue->mutex);
	return item;
}

void queue_stop(Queue *queue) {
	pthread_mutex_lock(&queue->mutex);
	queue->done = 1;
	pthread_cond_broadcast(&queue->not_empty);
	pthread_cond_broadcast(&queue->not_full);
	pthread_mutex_unlock(&queue->mutex);
}

size_t queue_size(Queue *queue) {
	pthread_mutex_lock(&queue->mutex);
	size_t count = queue->count;
	pthread_mutex_unlock(&queue->mutex);
	return count;
}
