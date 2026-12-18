// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef QUEUE_H
#define QUEUE_H

#include <stddef.h>

struct queue_entry {
	char *path;

	bool playing;

	bool decoupled;
	struct queue_entry *next;
	struct queue_entry *prev;
};

struct queue_entry *queue_create(char *path);
u8 queue_destroy(struct queue_entry *entry);
u8 queue_move(struct queue_entry *source, struct queue_entry *target);

struct queue_entry *queue_get_current();
struct queue_entry *queue_get_start();
struct queue_entry *queue_get_indexed(size_t index);
size_t queue_count();
size_t queue_count_decoupled();

u8 queue_all(struct queue_entry **buffer);

struct queue_entry *queue_step();

#endif
