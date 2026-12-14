// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
	uint8_t *data;
	size_t   capacity;

	size_t head;
	size_t tail;

	pthread_mutex_t mutex;
	pthread_cond_t  not_full;
	pthread_cond_t  not_empty;

	bool block_write;
	bool block_read;
} RingBuffer;

size_t ringbuf_write(RingBuffer *rb, const void *src_data,  size_t size);
size_t ringbuf_read(RingBuffer *rb, void *dest_data, size_t size);

int ringbuf_clear(RingBuffer *rb);

int ringbuf_create(RingBuffer **rb, size_t capacity, bool block_write, bool block_read);
int ringbuf_destroy(RingBuffer **rb);

#endif
