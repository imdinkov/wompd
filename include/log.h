// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef LOG_H
#define LOG_H

typedef enum {
	LOG_LVL_ERROR = 0,
	LOG_LVL_WARN  = 1,
	LOG_LVL_INFO  = 2,
	LOG_LVL_DEBUG = 3,
} log_level;

typedef enum {
	LOG_MOD_SYSLOG = 0,
	LOG_MOD_STDIO  = 1,
} log_mode;

void log_open(const char *ident, log_mode mode);
void log_close();
void log_msg(log_level level, const char *fmt, ...);

#endif
