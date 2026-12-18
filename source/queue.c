// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "queue.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct queue_entry *entry_start = nullptr;
struct queue_entry *entry_current = nullptr;
size_t entry_count = 0;
size_t entry_count_decoupled = 0;

struct queue_entry *queue_create(char *path) {
	struct queue_entry *entry = malloc(sizeof(struct queue_entry));
	if (!entry) {
		LOG_ERROR("Failed to allocate memory for Queue entry structure: %s (code %d)", strerror(errno), errno);
		return nullptr;
	}

	memset(entry, 0, sizeof(struct queue_entry));

	entry->path = path;

	entry->playing = false;

	if (entry_count == 0) {
		entry_start = entry;
		entry_current = entry;
		entry->decoupled = false;
		entry_count++;
	} else {
		entry->decoupled = true;
		entry_count_decoupled++;
	}

	return entry;
}

u8 queue_destroy(struct queue_entry *entry) {
	if (!entry->decoupled) {
		if (entry_current == entry) {
			if (entry_start != entry) entry_current = entry->prev;
			else entry_current = entry->next;
		}
		if (entry_start == entry) entry_start = entry->next;

		struct queue_entry *source_next = entry->next;
		struct queue_entry *source_prev = entry->prev;

		source_prev->next = source_next;
		source_next->prev = source_prev;

		entry_count--;
	} else entry_count_decoupled--;

	free(entry);
	entry = nullptr;

	return RET_SUCCESS;
}

u8 queue_move(struct queue_entry *source, struct queue_entry *target) {
	if (source->decoupled) {
		if (entry_count == 1) {
			target->next = source;
			target->prev = source;

			source->next = target;
			source->prev = target;
		} else {
			struct queue_entry *target_next = target->next;

			target->next = source;
			target_next->prev = source;

			source->prev = target;
			source->next = target_next;
		}

		source->decoupled = false;
		entry_count++;
		entry_count_decoupled--;
	} else {
		if (entry_start == source) entry_start = source->next;

		struct queue_entry *target_next = target->next;

		struct queue_entry *source_next = source->next;
		struct queue_entry *source_prev = source->prev;

		source_prev->next = source_next;
		source_next->prev = source_prev;

		target->next = source;
		target_next->prev = source;

		source->prev = target;
		source->next = target_next;
	}

	return RET_SUCCESS;
}

struct queue_entry *queue_get_start() {
	return entry_start;
}

struct queue_entry *queue_get_current() {
	return entry_current;
}

struct queue_entry *queue_get_indexed(size_t index) {
	if (entry_count <= index) return nullptr;

	struct queue_entry *entry = entry_start;
	for (size_t i = 0; i < index; i++) {
		entry = entry->next;
	}

	return entry;
}

size_t queue_count() {
	return entry_count;
}

size_t queue_count_decoupled() {
	return entry_count_decoupled;
}

u8 queue_all(struct queue_entry **buffer) {
	struct queue_entry *entry = entry_current;

	for (size_t i = 0; i < entry_count; i++) {
		buffer[i] = entry;
		entry = entry->next;
	}

	return RET_SUCCESS;
}

struct queue_entry *queue_step() {
	entry_current = entry_current->next;

	return entry_current;
}
