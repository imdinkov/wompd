// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "queue.h"
#include "types.h"

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

size_t capacity;

struct queue_entry *queue_insert(struct queue_entry *entry_perv, char *path) {
	struct queue_entry *entry = malloc(sizeof(struct queue_entry));
	if (!entry) {
		LOG_ERROR("Failed to allocate memory for Queue entry structure: %s (code %d)", strerror(errno), errno);
		return nullptr;
	}

	memset(entry, 0, sizeof(struct queue_entry));

	entry->path = path;

	if (entry_perv != NULL) {
		entry->prev = entry_perv;
		entry->next = entry_perv->next;

		entry->prev->next = entry;
		entry->next->prev = entry;
	}

	capacity++;

	return entry;
}

u8 queue_remove(struct queue_entry *entry) {
	free(entry);
	entry = NULL;

	capacity--;

	return RET_SUCCESS;
}
