#include "../miniaudio/miniaudio.h"

#include <stdio.h>

static ma_engine engine;

static ma_result result;
static ma_decoder decoder;
static ma_device_config device_config;
static ma_device device;

void play_file(char *audio_file) {
    ma_result result;
    ma_sound sound;

    result = ma_engine_init(NULL, &engine);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Engine init unsuccessful\n");
    }
    ma_engine_play_sound(&engine, audio_file, NULL);
    // ma_sound_init_from_file(&engine, audio_file, 0, NULL, NULL, &sound);
    // ma_engine_uninit(&engine);
}

void uninit_data(void) {
    ma_device_uninit(&device);
    ma_decoder_uninit(&decoder);
}


void data_callback(ma_device *p_device, void *p_output, const void *p_input, ma_uint32 frame_count) {
    ma_decoder *p_decoder = (ma_decoder *)p_device->pUserData;
    if (p_decoder == NULL) {
        return;
    }

    ma_decoder_read_pcm_frames(p_decoder, p_output, frame_count, NULL);
    (void)p_input;
}

void init_file(char *audio_file) {
    result = ma_decoder_init_file(audio_file, NULL, &decoder);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Could not load file: %s\n", audio_file);
        return;
    }

    device_config = ma_device_config_init(ma_device_type_playback);
    device_config.playback.format = decoder.outputFormat;
    device_config.playback.channels = decoder.outputChannels;
    device_config.sampleRate = decoder.outputSampleRate;
    device_config.dataCallback = data_callback;
    device_config.pUserData = &decoder;

    if (ma_device_init(NULL, &device_config, &device) != MA_SUCCESS) {
        fprintf(stderr, "Failed to open playback device\n");
        ma_decoder_uninit(&decoder);
        return;
    }

    if (ma_device_start(&device) != MA_SUCCESS) {
        fprintf(stderr, "Failed to start playback device\n");
        ma_device_uninit(&device);
        ma_decoder_uninit(&decoder);
        return;
    }

}


// void data_callback(ma_device* p_device, void* p_output, const void* p_input, ma_uint32 frame_count) {
//     ma_decoder *p_decoder = (ma_decoder *)
// }