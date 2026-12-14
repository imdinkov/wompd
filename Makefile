# Copyright (C) 2026 Ivan Dinkov
# SPDX-License-Identifier: GPL-3.0-only

SRC_DIR   = source
INC_DIR   = include
BUILD_DIR = build

# Fetch PipeWire flags dynamically via pkg-config
PW_CFLAGS = $(shell pkg-config --cflags libpipewire-0.3)
PW_LIBS   = $(shell pkg-config --libs   libpipewire-0.3)

# Fetch FFmpeg flags dynamically via pkg-config
AV_CFLAGS = $(shell pkg-config --cflags libavcodec libavformat libavutil libswresample)
AV_LIBS   = $(shell pkg-config --libs   libavcodec libavformat libavutil libswresample)

PKG_CFLAGS = $(PW_CFLAGS) $(AV_CFLAGS)
PKG_LIBS   = $(PW_LIBS) $(AV_LIBS)

CCMD = clang
# Added -g for debug symbols and -O0 to disable optimization
# CFLAGS = -g -O0 -Wall -Wextra -std=gnu23 -I$(INC_DIR) -include types.h -include log.h $(PKG_CFLAGS)
CFLAGS = -O2 -Wall -Wextra -std=gnu23 -I$(INC_DIR) -include types.h -include log.h $(PKG_CFLAGS)

TARGET = $(BUILD_DIR)/wompd

SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

$(TARGET): $(OBJECTS)
	$(CCMD) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(PKG_LIBS) -lm

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CCMD) $(CFLAGS) -c $< -o $@

.PHONY: clean run

clean:
	rm -rf $(BUILD_DIR)

run: $(TARGET)
	./$(TARGET)
