// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef PLAYBACK_H
#define PLAYBACK_H

#include "audio.h"
#include "decoder.h"
#include "ring_buffer.h"

typedef enum {
	PLAYBACK_STATE_PAUSED  = 0,
	PLAYBACK_STATE_PLAYING = 1,
} PlaybackState;

typedef struct {
	const char *path;

	AudioStream   *audio;
	DecoderStream *decoder;
	RingBuffer    *ringbuf;

	PlaybackState state;
} PlaybackTrack;

u8 playback_init(int *argc, char **argv[]);
u8 playback_deinit(void);

PlaybackTrack *playback_open(const char *path);
u8 playback_close(PlaybackTrack *track);

u8 playback_play(PlaybackTrack *track);
u8 playback_pause(PlaybackTrack *track);

u8 playback_seek(PlaybackTrack *track, u64 target_ms); // measured in milliseconds

/*
u64 playback_get_sample_position(void);
u64 playback_get_sample_duration(void);
u64 playback_get_time_position(void); // measured in milliseconds
u64 playback_get_time_duration(void); // measured in milliseconds
f32 playback_get_progress_ratio(void);
*/

#endif
