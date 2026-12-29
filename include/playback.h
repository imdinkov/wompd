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

int playback_init(int *argc, char **argv[]);
int playback_deinit(void);

PlaybackTrack *playback_open(const char *path);
int playback_close(PlaybackTrack *track);

int playback_play(PlaybackTrack *track);
int playback_pause(PlaybackTrack *track);

int playback_seek(PlaybackTrack *track, uint64_t target_ms); // measured in milliseconds

/*
u64 playback_get_sample_position(void);
u64 playback_get_sample_duration(void);
u64 playback_get_time_position(void); // measured in milliseconds
u64 playback_get_time_duration(void); // measured in milliseconds
f32 playback_get_progress_ratio(void);
*/

#endif
