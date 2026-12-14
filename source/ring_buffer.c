// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "ring_buffer.h"

#include <stdlib.h>
#include <string.h>

size_t ringbuf_write(RingBuffer *rb, const void *src_data, size_t size) {
	const uint8_t *bytes = src_data;

	size_t remaining = size;
	size_t offset = 0;

	pthread_mutex_lock(&rb->mutex);

	while (remaining > 0) {
		size_t available_space = rb->capacity - 1 - ((rb->head - rb->tail) & (rb->capacity - 1));

		if (available_space == 0) {
			if (!rb->block_write) break;
			pthread_cond_wait(&rb->not_full, &rb->mutex);
			continue;
		}

		size_t chunk = (remaining < available_space) ? remaining : available_space;
		size_t mask = rb->capacity - 1;
		size_t head_index = rb->head & mask;
		size_t remaining_buffer = rb->capacity - head_index;

		if (chunk <= remaining_buffer) {
			memcpy(&rb->data[head_index], bytes + offset, chunk);
		} else {
			memcpy(&rb->data[head_index], bytes + offset, remaining_buffer);
			memcpy(&rb->data[0], bytes + offset + remaining_buffer, chunk - remaining_buffer);
		}

		rb->head += chunk;
		remaining -= chunk;
		offset += chunk;

		pthread_cond_signal(&rb->not_empty);

		if (!rb->block_write) break;
	}

	pthread_mutex_unlock(&rb->mutex);
	return size - remaining;
}

size_t ringbuf_read(RingBuffer *rb, void *dest_data, size_t size) {
	uint8_t *bytes = dest_data;

	size_t remaining = size;
	size_t offset = 0;

	pthread_mutex_lock(&rb->mutex);

	while (remaining > 0) {
		size_t available_data = (rb->head - rb->tail) & (rb->capacity - 1);

		if (available_data == 0) {
			if (!rb->block_read) break;
			pthread_cond_wait(&rb->not_empty, &rb->mutex);
			continue;
		}

		size_t chunk = (remaining < available_data) ? remaining : available_data;
		size_t mask = rb->capacity - 1;
		size_t tail_index = rb->tail & mask;
		size_t remaining_buffer = rb->capacity - tail_index;

		if (chunk <= remaining_buffer) {
			memcpy(bytes + offset, &rb->data[tail_index], chunk);
		} else {
			memcpy(bytes + offset, &rb->data[tail_index], remaining_buffer);
			memcpy(bytes + offset + remaining_buffer, &rb->data[0], chunk - remaining_buffer);
		}

		rb->tail += chunk;
		remaining -= chunk;
		offset += chunk;

		pthread_cond_signal(&rb->not_full);

		if (!rb->block_read) break;
	}

	pthread_mutex_unlock(&rb->mutex);
	return size - remaining;
}

int ringbuf_clear(RingBuffer *rb) {
	pthread_mutex_lock(&rb->mutex);
	
	rb->head = 0;
	rb->tail = 0;
	
	pthread_cond_broadcast(&rb->not_full);
	
	pthread_mutex_unlock(&rb->mutex);

	return 0;
}

int ringbuf_create(RingBuffer **rb, size_t capacity, bool block_write, bool block_read) {
	if (capacity == 0 || (capacity & (capacity - 1)) != 0) return -1;

	*rb = malloc(sizeof(RingBuffer));
	if (!*rb) return -1;

	memset(*rb, 0, sizeof(RingBuffer));

	(*rb)->data = malloc(capacity);
	if (!(*rb)->data) {
		free(*rb);
		*rb = NULL;
		return -1;
	}

	(*rb)->capacity = capacity;
	(*rb)->head = 0;
	(*rb)->tail = 0;
	(*rb)->block_write = block_write;
	(*rb)->block_read = block_read;

	pthread_mutex_init(&(*rb)->mutex, NULL);
	pthread_cond_init(&(*rb)->not_full, NULL);
	pthread_cond_init(&(*rb)->not_empty, NULL);

	return 0;
}

int ringbuf_destroy(RingBuffer **rb) {
	if (!*rb) return 0;

	pthread_mutex_destroy(&(*rb)->mutex);
	pthread_cond_destroy(&(*rb)->not_full);
	pthread_cond_destroy(&(*rb)->not_empty);

	free((*rb)->data);
	free(*rb);

	*rb = NULL;

	return 0;
}
