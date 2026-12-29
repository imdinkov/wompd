// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#ifndef DECODER_H
#define DECODER_H

#include <stdint.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>

#include "ring_buffer.h"

typedef enum {
	DECODER_STATE_STOPPED = 0,
	DECODER_STATE_PAUSED  = 1,
	DECODER_STATE_PLAYING = 2,
} DecoderState;

typedef enum {
	DECODER_CHANNELS_MONO   = 1,
	DECODER_CHANNELS_STEREO = 2,
} DecoderChannels;

typedef struct {
	AVFormatContext *format_context;
	AVCodecContext *codec_context;
	SwrContext *resampler_context;

	int stream_index;

	uint32_t sample_rate;

	DecoderChannels channels;

	uint64_t sample_duration;
	uint64_t sample_position;

	bool seek_requested;
	uint64_t seek_target; // microseconds

	RingBuffer *ring_buffer;

	pthread_t thread;

	DecoderState state;
	pthread_mutex_t mutex;
	pthread_cond_t cond;
} DecoderStream;

DecoderStream *decoder_open(const char *path, const DecoderChannels channels);
int decoder_close(DecoderStream *decoder);

int decoder_play(DecoderStream *decoder);
int decoder_pause(DecoderStream *decoder);

int decoder_seek(DecoderStream *decoder, uint64_t target);

uint64_t decoder_get_sample_position(DecoderStream *decoder);
uint64_t decoder_get_sample_duration(DecoderStream *decoder);

#endif
