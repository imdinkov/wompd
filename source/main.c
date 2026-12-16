// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "playback.h"
#include <unistd.h>

// Temporary code for testing.
#define EXAMPLE_PATH "./example.webm"
#define EXAMPLE_DUR 207721000

int main(int argc, char *argv[]) {
#ifdef DEBUG
	LOG_WARN("In debug mode");
#endif

	playback_init(&argc, &argv);

	PlaybackTrack *track = playback_open(EXAMPLE_PATH);
	playback_play(track);

	track->decoder->sample_duration = EXAMPLE_DUR;

	LOG_DEBUG("%d", track->decoder->sample_duration);
	LOG_DEBUG("%d", track->decoder->sample_duration / 4);
	LOG_DEBUG("%d", track->decoder->sample_duration / 2);

	while (true) {
		/*
		sleep(5);

		LOG_DEBUG("action 1");
		playback_seek(track, track->decoder->sample_duration / 4);

		sleep(5);

		LOG_DEBUG("action 2");
		playback_seek(track, track->decoder->sample_duration / 2);

		sleep(10);

		LOG_DEBUG("action 3");
		playback_seek(track, track->decoder->sample_duration - 10000000);
		*/

		//pthread_join(decoder->thread, NULL);
	}

	playback_close(track);
	playback_deinit();
	return RET_SUCCESS;
}
