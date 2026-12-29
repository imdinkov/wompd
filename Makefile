# Copyright (C) 2026 Ivan Dinkov
# SPDX-License-Identifier: GPL-3.0-only

SRC_DIR   = source
INC_DIR   = include
BUILD_ROOT = build

MODE ?= release

BUILD_DIR = $(BUILD_ROOT)/$(MODE)

# Fetch PipeWire flags dynamically via pkg-config
PW_CFLAGS = $(shell pkg-config --cflags libpipewire-0.3)
PW_LIBS   = $(shell pkg-config --libs   libpipewire-0.3)

# Fetch FFmpeg flags dynamically via pkg-config
AV_CFLAGS = $(shell pkg-config --cflags libavcodec libavformat libavutil libswresample)
AV_LIBS   = $(shell pkg-config --libs   libavcodec libavformat libavutil libswresample)

PKG_CFLAGS = $(PW_CFLAGS) $(AV_CFLAGS)
PKG_LIBS   = $(PW_LIBS) $(AV_LIBS)

CCMD = clang
CFLAGS_BASE = -Wall -Wextra -std=gnu23 -I$(INC_DIR) -include status.h -include math_def.h -include log.h $(PKG_CFLAGS)

ifeq ($(MODE), debug)
	CFLAGS_MODE = -g -O0 -DDEBUG
else
	CFLAGS_MODE = -O2 -DNDEBUG
endif

CFLAGS = $(CFLAGS_BASE) $(CFLAGS_MODE)

TARGET = $(BUILD_DIR)/wompd
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

$(TARGET): $(OBJECTS)
	$(CCMD) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(PKG_LIBS) -lm

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CCMD) $(CFLAGS) -c $< -o $@

.PHONY: debug release clean run run-debug

debug:
	@$(MAKE) MODE=debug

release:
	@$(MAKE) MODE=release

clean:
	rm -rf $(BUILD_ROOT)

run: $(TARGET)
	./$(TARGET)

run-debug:
	@$(MAKE) MODE=debug run
