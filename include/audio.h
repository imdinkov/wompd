// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef AUDIO_H
#define AUDIO_H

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

	u32 sample_rate;

	AudioChannels channels;
	
	u64 sample_duration;
	u64 sample_position;

	RingBuffer *ringbuf;

	AudioState state;
} AudioStream;

u8 audio_init(int *argc, char **argv[]);
u8 audio_deinit(void);

AudioStream *audio_open(const u32 sample_rate, const AudioChannels channels, const u64 sample_duration);
u8 audio_close(AudioStream *audio);

u8 audio_play(AudioStream *audio);
u8 audio_pause(AudioStream *audio);

#endif
