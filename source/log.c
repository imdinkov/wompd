// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "log.h"

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

static uint8_t minimum_log_level = LOG_LEVEL_DEBUG;
static uint8_t minimum_errout_level = LOG_LEVEL_WARN;

static const char *level_name(uint8_t level) {
	switch (level) {
		case LOG_LEVEL_DEBUG: return "DEBUG";
		case LOG_LEVEL_INFO:  return "INFO";
		case LOG_LEVEL_WARN:  return "WARN";
		case LOG_LEVEL_ERROR: return "ERROR";
		case LOG_LEVEL_FATAL: return "FATAL";
		default:              return "UNKNOWN_LEVEL";
	}
}

void logger_log(uint8_t level, const char *fmt, ...) {
    if (level < minimum_log_level) return;

		FILE *stream = level >= minimum_errout_level ? stderr : stdout;

    time_t raw_time = time(NULL);
    struct tm *time_info = localtime(&raw_time);

    char timestamp[32];

		if (time_info != NULL) strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", time_info);
		else snprintf(timestamp, sizeof(timestamp), "UNKNOWN_TIME");

    fprintf(stream, "[%s][%s]: ", timestamp, level_name(level));

    va_list args;
    va_start(args, fmt);
    vfprintf(stream, fmt, args);
    va_end(args);

    fputc('\n', stream);
    fflush(stream);
}

void logger_set_minimum_log_level(uint8_t level)    { minimum_log_level =    level; }
void logger_set_minimum_errout_level(uint8_t level) { minimum_errout_level = level; }
