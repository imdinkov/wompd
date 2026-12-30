// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "log.h"

#include <stdarg.h>
#include <stdio.h>
#include <syslog.h>
#include <time.h>

static log_mode global_mode;

static const char *level_stdio(log_level level) {
	switch (level) {
		case LOG_LVL_ERROR: return "ERROR";
		case LOG_LVL_WARN:  return "WARNING";
		case LOG_LVL_INFO:  return "INFO";
		case LOG_LVL_DEBUG: return "DEBUG";
		default:            return "INFO";
	}
}

static int level_syslog(log_level level) {
	switch (level) {
		case LOG_LVL_ERROR: return LOG_ERR;
		case LOG_LVL_WARN:  return LOG_WARNING;
		case LOG_LVL_INFO:  return LOG_INFO;
		case LOG_LVL_DEBUG: return LOG_DEBUG;
		default:            return LOG_INFO;
	}
}

void log_open(const char *ident, log_mode mode) {
	global_mode = mode;
	if (global_mode == LOG_MOD_SYSLOG) openlog(ident, LOG_PID | LOG_NDELAY, LOG_DAEMON);
}

void log_close() {
	closelog();
}

void log_msg(log_level level, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);

	char body[512];
	vsnprintf(body, sizeof(body), fmt, args);

	if (global_mode == LOG_MOD_SYSLOG) syslog(level_syslog(level), "%s", body);
	else {
		time_t raw_time = time(NULL);
    struct tm *time_info = localtime(&raw_time);

    char timestamp[32];

		if (time_info != NULL) strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", time_info);
		else snprintf(timestamp, sizeof(timestamp), "UNKNOWN_TIME");

		fprintf(stdout, "%s [%s] %s\n", timestamp, level_stdio(level), body);
	}

	va_end(args);
}
