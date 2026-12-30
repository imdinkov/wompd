// Copyright (C) 2026 Ivan Dinkov
// SPDX-License-Identifier: GPL-3.0-only

#include "audio.h"

#include "float32.h"

#include <pipewire/pipewire.h>

#define AUDIO_LOOP_NAME   "wompd-pipewire-audio-loop"
#define AUDIO_STREAM_NAME "wompd-pipewire-audio-stream"

struct pw_thread_loop *loop;
struct pw_context     *context;
struct pw_core        *core;

static void audio_process(void *data) {
	AudioStream *audio = data;

	struct pw_buffer *b = pw_stream_dequeue_buffer(audio->stream);
	if (!b) return;

	struct spa_buffer *buf = b->buffer;
	float32_t *samples = buf->datas[0].data;
	if (!samples) return;

	uint32_t stride = audio->channels * sizeof(float32_t);
	uint32_t n_frames = buf->datas[0].maxsize / stride;

	if (b->requested) n_frames = SPA_MIN((uint32_t)b->requested, n_frames);

	size_t requested_bytes = n_frames * audio->channels * sizeof(float32_t);
	size_t bytes_read = ringbuf_read(audio->ringbuf, samples, requested_bytes);

	if (bytes_read < requested_bytes) memset((uint8_t *)samples + bytes_read, 0, (requested_bytes - bytes_read));

	buf->datas[0].chunk->offset = 0;
	buf->datas[0].chunk->stride = stride;
	buf->datas[0].chunk->size = requested_bytes;

	pw_stream_queue_buffer(audio->stream, b);
}

static const struct pw_stream_events STREAM_EVENTS = {
	.version = PW_VERSION_STREAM_EVENTS,
	.process = &audio_process,
};

int audio_init(int *argc, char **argv[]) {
	pw_init(argc, argv);

	log_msg(LOG_LVL_INFO, "Compiled with libpipewire %s", pw_get_headers_version());
	log_msg(LOG_LVL_INFO, "Linked with libpipewire %s", pw_get_library_version());

	loop = pw_thread_loop_new(AUDIO_LOOP_NAME, NULL);	
	if (!loop) {
		log_msg(LOG_LVL_ERROR, "Failed to create PipeWire thread loop: %s (code %d)", strerror(errno), errno);
		return RET_FAILED;
	}

	context = pw_context_new(pw_thread_loop_get_loop(loop), NULL, 0);
	if (!context) {
		log_msg(LOG_LVL_ERROR, "Failed to create PipeWire context: %s (code %d)", strerror(errno), errno);
		return RET_FAILED;
	}

	core = pw_context_connect(context, NULL, 0);
	if (!core) {
		log_msg(LOG_LVL_ERROR, "Failed to connect PipeWire context: %s (code %d)", strerror(errno), errno);
		return RET_FAILED;
	}

	if (pw_thread_loop_start(loop) < 0) {
		log_msg(LOG_LVL_ERROR, "Failed to start PipeWire thread loop: %s (code %d)", strerror(errno), errno);
		return RET_FAILED;
	}

	return RET_SUCCESS;
}

int audio_deinit(void) {
	if (loop) pw_thread_loop_stop(loop);

	if (core) {
		pw_core_disconnect(core);
		core = NULL;
	}

	if (context) {
		pw_context_destroy(context);
		context = NULL;
	}

	if (loop) {
		pw_thread_loop_destroy(loop);
		loop = NULL;
	}

	pw_deinit();

	return RET_SUCCESS;
}

AudioStream *audio_open(const uint32_t sample_rate, const AudioChannels channels, const uint64_t sample_duration) {
	AudioStream *audio = malloc(sizeof(AudioStream));
	if (!audio) {
		log_msg(LOG_LVL_ERROR, "Failed to allocate memory for Audio structure: %s (code %d)", strerror(errno), errno);
		return nullptr;
	}

	memset(audio, 0, sizeof(AudioStream));

	audio->state = AUDIO_STATE_STOPPED;
	audio->sample_rate     = sample_rate;
	audio->channels = channels;
	audio->sample_duration = sample_duration;

	struct spa_audio_info_raw audio_info = {0};
	audio_info.format   = SPA_AUDIO_FORMAT_F32_LE;
	audio_info.rate     = audio->sample_rate;
	audio_info.channels = audio->channels;
	
	if (audio->channels == AUDIO_CHANNELS_MONO) {
		audio_info.position[0] = SPA_AUDIO_CHANNEL_MONO;
	} else if (audio->channels == AUDIO_CHANNELS_STEREO) {
		audio_info.position[0] = SPA_AUDIO_CHANNEL_FL;
		audio_info.position[1] = SPA_AUDIO_CHANNEL_FR;
	} else {
		log_msg(LOG_LVL_ERROR, "Unsupported channel count: %d (Only mono and stereo are supported)", audio->channels);
		goto cleanup;
	}

	struct pw_properties *stream_props = pw_properties_new(
			PW_KEY_MEDIA_TYPE,     "Audio",
			PW_KEY_MEDIA_CATEGORY, "Playback",
			PW_KEY_MEDIA_ROLE,     "Music",
			NULL);
	if (!stream_props) {
		log_msg(LOG_LVL_ERROR, "Failed to create PipeWire stream properties: %s (code %d)", strerror(errno), errno);
		goto cleanup;
	}

	pw_thread_loop_lock(loop);

	audio->stream = pw_stream_new(core, AUDIO_STREAM_NAME, stream_props);
	if (!audio->stream) {
		log_msg(LOG_LVL_ERROR, "Failed to create PipeWire stream: %s (code %d)", strerror(errno), errno);
		pw_thread_loop_unlock(loop);
		pw_properties_free(stream_props);
		goto cleanup;
	}
	stream_props = NULL;

	spa_zero(audio->stream_listener);
	pw_stream_add_listener(audio->stream, &audio->stream_listener, &STREAM_EVENTS, audio);

	const struct spa_pod *stream_params[1];
	uint8_t buffer[1024];
	struct spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
	stream_params[0] = spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &audio_info);
	if (!stream_params[0]) {
		log_msg(LOG_LVL_ERROR, "Failed to build PipeWire SPA audio format pod: %s (code %d)", strerror(errno), errno);
		pw_thread_loop_unlock(loop);
		goto cleanup;
	}	

	if (pw_stream_connect(
				audio->stream,
				PW_DIRECTION_OUTPUT,
				PW_ID_ANY,
				PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS | PW_STREAM_FLAG_INACTIVE,
				stream_params,
				1) < 0) {
		log_msg(LOG_LVL_ERROR, "Failed to connect PipeWire stream: %s (code %d)", strerror(errno), errno);
		pw_thread_loop_unlock(loop);
		goto cleanup;
	}

	audio->state = AUDIO_STATE_PAUSED;

	pw_thread_loop_unlock(loop);

	return audio;

cleanup:
	audio_close(audio);
	return nullptr;
}

int audio_close(AudioStream *audio) {
	pw_thread_loop_lock(loop);
	
	if (audio->stream) {
		pw_stream_destroy(audio->stream);
		audio->stream = NULL;
		spa_zero(audio->stream_listener);
	}

	free(audio);
	audio = NULL;

	pw_thread_loop_unlock(loop);

	return RET_SUCCESS;
}

int audio_play(AudioStream *audio) {
	if (audio->state == AUDIO_STATE_PLAYING) return RET_SUCCESS;

	pw_thread_loop_lock(loop);

	int res = pw_stream_set_active(audio->stream, true);
	if (res < 0) {
		log_msg(LOG_LVL_ERROR, "Failed to activate PipeWire stream: %s (code %d)", strerror(-res), -res);
		pw_thread_loop_unlock(loop);
		return RET_FAILED;
	}

	audio->state = AUDIO_STATE_PLAYING;

	pw_thread_loop_unlock(loop);

	return RET_SUCCESS;
}

int audio_pause(AudioStream *audio) {
	if (audio->state == AUDIO_STATE_PAUSED) return RET_SUCCESS;

	pw_thread_loop_lock(loop);

	int res = pw_stream_set_active(audio->stream, false);
	if (res < 0) {
		log_msg(LOG_LVL_ERROR, "Failed to deactivate PipeWire stream: %s (code %d)", strerror(-res), -res);
		pw_thread_loop_unlock(loop);
		return RET_FAILED;
	}

	audio->state = AUDIO_STATE_PAUSED;

	pw_thread_loop_unlock(loop);

	return RET_SUCCESS;
}
