// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "decoder.h"

#include "float32.h"

#define MAX_SAMPLES_PER_CHANNEL 8192

static void *decoder_process(void *data) {
	DecoderStream *decoder = data;

	AVPacket *packet = av_packet_alloc();
	AVFrame  *frame  = av_frame_alloc();
	if (!packet || !frame) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate packet or frame in decoder thread");
		if (packet) av_packet_free(&packet);
		if (frame) av_frame_free(&frame);
		return NULL;
	}

	uint8_t *audio_block = malloc(MAX_SAMPLES_PER_CHANNEL * decoder->channels * sizeof(float32_t));
	if (!audio_block) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate memory for resampled audio block: %s (code %d)", strerror(errno), errno);
		return NULL;
	}

	while (true) {
		int res = 0;

		pthread_mutex_lock(&decoder->mutex);

		while (decoder->state == DECODER_STATE_PAUSED) {
			pthread_cond_wait(&decoder->cond, &decoder->mutex);
		}

		if (decoder->state == DECODER_STATE_STOPPED) {
			pthread_mutex_unlock(&decoder->mutex);
			break;
		}

		if (decoder->seek_requested) {
			int64_t target_ts = av_rescale_q((int64_t)decoder->seek_target, AV_TIME_BASE_Q, decoder->format_context->streams[decoder->stream_index]->time_base);

			int64_t min_ts = INT64_MIN;
			int64_t max_ts = INT64_MAX;

			res = avformat_seek_file(decoder->format_context, decoder->stream_index, min_ts, target_ts, max_ts, AVSEEK_FLAG_BACKWARD);

			avcodec_flush_buffers(decoder->codec_context);
			swr_init(decoder->resampler_context);

			ringbuf_clear(decoder->ring_buffer);

			decoder->seek_requested = false;
		}

		pthread_mutex_unlock(&decoder->mutex);

		res = av_read_frame(decoder->format_context, packet);
		if (res < 0) break;

		if (packet->stream_index != decoder->stream_index) {
			av_packet_unref(packet);
			continue;
		}

		res = avcodec_send_packet(decoder->codec_context, packet);
		if (res < 0) {
			av_packet_unref(packet);
			continue;
		}

		while (res >= 0) {
			res = avcodec_receive_frame(decoder->codec_context, frame);
			if (res == AVERROR(EAGAIN) || res == AVERROR_EOF) break;
			if (res < 0) break;

			uint8_t *out_planes[1] = { audio_block };
			int converted_count = swr_convert(decoder->resampler_context, out_planes, MAX_SAMPLES_PER_CHANNEL, (const uint8_t **)frame->data, frame->nb_samples);

			if (converted_count < 0) {
				char err_buf[AV_ERROR_MAX_STRING_SIZE];
				av_strerror(converted_count, err_buf, sizeof(err_buf));
				log_msg(LOG_LVL_ERROR, "Error during swr_convert: %s (code: %d)", err_buf, converted_count);
			} else if (converted_count > 0) {
				size_t bytes_to_write = converted_count * decoder->channels * sizeof(float32_t);
				ringbuf_write(decoder->ring_buffer, audio_block, bytes_to_write);
			}

			av_frame_unref(frame);
		}

		av_packet_unref(packet);
	}

	free(audio_block);

	av_packet_free(&packet);
	av_frame_free(&frame);

	return NULL;
}

DecoderStream *decoder_open(const char *path, const DecoderChannels channels) {
	DecoderStream *decoder = malloc(sizeof(DecoderStream));
	if (!decoder) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate memory for Decoder structure: %s (code %d)", strerror(errno), errno);
		return nullptr;
	}

	memset(decoder, 0, sizeof(DecoderStream));

	decoder->state = DECODER_STATE_STOPPED;

	pthread_mutex_init(&decoder->mutex, NULL);
	pthread_cond_init(&decoder->cond, NULL);

	char error_buffer[AV_ERROR_MAX_STRING_SIZE];
	int res = 0;

	res = avformat_open_input(&decoder->format_context, path, NULL, NULL);
	if (res < 0) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to open input file '%s': %s (code: %d)", path, error_buffer, res);
		return decoder;
	}

	res = avformat_find_stream_info(decoder->format_context, NULL);
	if (res < 0) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to find audio stream info for '%s': %s (code: %d)", path, error_buffer, res);
		goto cleanup;
	}

	res = av_find_best_stream(decoder->format_context, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
	if (res < 0) {
		log_msg(LOG_LVL_ERROR, "No audio stream found in file: %s", path);
		goto cleanup;
	}
	decoder->stream_index = res;

	AVCodecParameters *codec_params = decoder->format_context->streams[decoder->stream_index]->codecpar;
	const AVCodec *codec = avcodec_find_decoder(codec_params->codec_id);
	if (!codec) {
		log_msg(LOG_LVL_ERROR, "Unsupported codec ID: %d", codec_params->codec_id);
		goto cleanup;
	}

	decoder->codec_context = avcodec_alloc_context3(codec);
	if (!decoder->codec_context) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate codec context");
		goto cleanup;
	}

	res = avcodec_parameters_to_context(decoder->codec_context, codec_params);
	if (res < 0) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to copy codec parameters: %s (code: %d)", error_buffer, res);
		goto cleanup;
	}

	decoder->codec_context->pkt_timebase = decoder->format_context->streams[decoder->stream_index]->time_base;

	res = avcodec_open2(decoder->codec_context, codec, NULL);
	if (res < 0) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to open codec: %s (code: %d)", error_buffer, res);
		goto cleanup;
	}

	decoder->sample_rate = (uint32_t)decoder->codec_context->sample_rate;

	AVChannelLayout out_sample_channels = {0};
	if (channels == 0) {
		av_channel_layout_copy(&out_sample_channels, &decoder->codec_context->ch_layout);
		decoder->channels = (uint32_t)decoder->codec_context->ch_layout.nb_channels;
	} else {
		av_channel_layout_default(&out_sample_channels, channels);
		decoder->channels = channels;
	}

	res = swr_alloc_set_opts2(&decoder->resampler_context, &out_sample_channels, AV_SAMPLE_FMT_FLT, decoder->codec_context->sample_rate, &decoder->codec_context->ch_layout, decoder->codec_context->sample_fmt, decoder->codec_context->sample_rate, 0, NULL);

	av_channel_layout_uninit(&out_sample_channels);

	if (res < 0 || !decoder->resampler_context) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to allocate resampler context: %s (code: %d)", error_buffer, res);
		goto cleanup;
	}

	res = swr_init(decoder->resampler_context);
	if (res < 0) {
		av_strerror(res, error_buffer, sizeof(error_buffer));
		log_msg(LOG_LVL_ERROR, "Failed to initialize resampler: %s (code: %d)", error_buffer, res);
		goto cleanup;
	}

	AVStream *stream = decoder->format_context->streams[decoder->stream_index];

	int64_t duration_us = 0;
	if (stream->duration != AV_NOPTS_VALUE && stream->duration > 0) duration_us = av_rescale_q(stream->duration, stream->time_base, AV_TIME_BASE_Q);
	else if (decoder->format_context->duration != AV_NOPTS_VALUE && decoder->format_context->duration > 0) duration_us = decoder->format_context->duration;
	else if (decoder->format_context->bit_rate > 0 && decoder->format_context->pb) {
		int64_t file_size = avio_size(decoder->format_context->pb);
		if (file_size > 0) duration_us = (file_size * 8 * AV_TIME_BASE) / decoder->format_context->bit_rate;
	}

	decoder->sample_duration = av_rescale_q(duration_us, AV_TIME_BASE_Q, (AVRational){1, decoder->sample_rate});

	decoder->sample_position = 0;	

	decoder->state = DECODER_STATE_PAUSED;

	res = pthread_create(&decoder->thread, NULL, &decoder_process, decoder);
	if (res != 0) {
		log_msg(LOG_LVL_ERROR, "Failed to create decoder thread: %s (code %d)", strerror(res), res);
		decoder->state = DECODER_STATE_STOPPED;
		goto cleanup;
	}

	return decoder;

cleanup:
	decoder_close(decoder);
	return nullptr;
}

int decoder_close(DecoderStream *decoder) {
	pthread_mutex_lock(&decoder->mutex);
	decoder->state = DECODER_STATE_STOPPED;
	pthread_cond_signal(&decoder->cond);
	pthread_mutex_unlock(&decoder->mutex);

	pthread_join(decoder->thread, NULL);

	if (decoder->resampler_context) swr_free(&decoder->resampler_context);
	if (decoder->codec_context)     avcodec_free_context(&decoder->codec_context);
	if (decoder->format_context)    avformat_close_input(&decoder->format_context);

	pthread_mutex_destroy(&decoder->mutex);
	pthread_cond_destroy(&decoder->cond);

	free(decoder);
	decoder = NULL;

	return RET_SUCCESS;
}

int decoder_play(DecoderStream *decoder) {
	pthread_mutex_lock(&decoder->mutex);
	decoder->state = DECODER_STATE_PLAYING;
	pthread_cond_signal(&decoder->cond);
	pthread_mutex_unlock(&decoder->mutex);

	return RET_SUCCESS;
}

int decoder_pause(DecoderStream *decoder) {
	pthread_mutex_lock(&decoder->mutex);
	decoder->state = DECODER_STATE_PAUSED;
	pthread_cond_signal(&decoder->cond);
	pthread_mutex_unlock(&decoder->mutex);

	return RET_SUCCESS;
}

int decoder_seek(DecoderStream *decoder, uint64_t target) {
	pthread_mutex_lock(&decoder->mutex);

	decoder->seek_requested = true;
	decoder->seek_target = target;

	pthread_cond_signal(&decoder->cond);
	pthread_mutex_unlock(&decoder->mutex);

	return RET_SUCCESS;
}

uint64_t decoder_get_sample_position(DecoderStream *decoder) {
	pthread_mutex_lock(&decoder->mutex);
	uint64_t pos = decoder->sample_position;
	pthread_mutex_unlock(&decoder->mutex);

	return pos;
}

uint64_t decoder_get_sample_duration(DecoderStream *decoder) {
	return decoder ? decoder->sample_duration : 0;
}
