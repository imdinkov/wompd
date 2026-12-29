// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <spa/param/audio/format-utils.h>

#include "ring_buffer.h"

typedef enum {
	AUDIO_STATE_STOPPED = 0,
	AUDIO_STATE_PAUSED  = 1,
	AUDIO_STATE_PLAYING = 2,
} AudioState;

typedef enum {
	AUDIO_CHANNELS_MONO   = 1,
	AUDIO_CHANNELS_STEREO = 2,
} AudioChannels;

typedef struct {
	struct pw_stream *stream;
	struct spa_hook  stream_listener;

	uint32_t sample_rate;

	AudioChannels channels;
	
	uint64_t sample_duration;
	uint64_t sample_position;

	RingBuffer *ringbuf;

	AudioState state;
} AudioStream;

int audio_init(int *argc, char **argv[]);
int audio_deinit(void);

AudioStream *audio_open(const uint32_t sample_rate, const AudioChannels channels, const uint64_t sample_duration);
int audio_close(AudioStream *audio);

int audio_play(AudioStream *audio);
int audio_pause(AudioStream *audio);

#endif
