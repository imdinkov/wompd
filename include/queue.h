// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef QUEUE_H
#define QUEUE_H

struct queue_entry {
	char *path;

	struct queue_entry *next;
	struct queue_entry *prev;
};

u8 queue_init(void);
u8 queue_deinit(void);

struct queue_entry *queue_insert(struct queue_entry *entry_perv, char *path);
u8 queue_remove(struct queue_entry *entry);

const char *queue_get_next(void);

#endif
