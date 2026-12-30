// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "playback.h"

int playback_init(int *argc, char **argv[]) {
	audio_init(argc, argv);

	return RET_SUCCESS;
}

int playback_deinit(void) {
	audio_deinit();

	return RET_SUCCESS;
}

PlaybackTrack *playback_open(const char *path) {
	PlaybackTrack *track = malloc(sizeof(PlaybackTrack));
	if (!track) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate memory for Playback track structure: %s (code %d)", strerror(errno), errno);
		return nullptr;
	}

	memset(track, 0, sizeof(PlaybackTrack));

	track->path = path;

	track->state = PLAYBACK_STATE_PAUSED;

	ringbuf_create(&track->ringbuf, 131072, true, true);

	track->decoder = decoder_open(track->path, DECODER_CHANNELS_STEREO);
	track->decoder->ring_buffer = track->ringbuf;

	track->audio = audio_open(track->decoder->sample_rate, AUDIO_CHANNELS_STEREO, 1);
	track->audio->ringbuf = track->ringbuf;

	log_msg(LOG_LVL_INFO, "Playback opened: %s", track->path);

	return track;
}

int playback_close(PlaybackTrack *track) {
	ringbuf_clear(track->ringbuf);
	ringbuf_destroy(&track->ringbuf);

	decoder_close(track->decoder);
	audio_close(track->audio);

	const char *path = track->path;

	free(track);
	track = NULL;

	log_msg(LOG_LVL_INFO, "Playback closed: %s", path);

	return RET_SUCCESS;
}

int playback_play(PlaybackTrack *track) {
	decoder_play(track->decoder);
	audio_play(track->audio);

	log_msg(LOG_LVL_INFO, "Playback started: %s", track->path);

	return RET_SUCCESS;
}

int playback_pause(PlaybackTrack *track) {
	audio_pause(track->audio);
	decoder_pause(track->decoder);

	log_msg(LOG_LVL_INFO, "Playback stoped: %s", track->path);

	return RET_SUCCESS;
}

int playback_seek(PlaybackTrack *track, uint64_t target_ms) {
	decoder_seek(track->decoder, target_ms);

	return RET_SUCCESS;
}

/*
u64 playback_get_sample_position(void) {}
u64 playback_get_sample_duration(void) {}
u64 playback_get_time_position(void) {}
u64 playback_get_time_duration(void) {}
f32 playback_get_progress_ratio(void) {}
*/
