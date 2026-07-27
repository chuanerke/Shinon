#include "../miniaudio/miniaudio.h"

#include <stdio.h>

/*
    TODO: init_file for decoder only and less globals
*/

static ma_result result;
static ma_decoder decoder;
static ma_device_config device_config;
static ma_device device;

static float sec_cursor;
static float sec_length;


float get_length(void) {
    return sec_length;
}

float get_cursor(void) {
    return sec_cursor;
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
    
    ma_uint64 total_frames;
    ma_decoder_read_pcm_frames(p_decoder, p_output, frame_count, &total_frames);
    if (total_frames == 0) {
        fprintf(stderr, "Total frames not set\n");
        return;
    }

    if ((result = ma_data_source_get_cursor_in_seconds(p_decoder, &sec_cursor) != MA_SUCCESS)) {
        fprintf(stderr, "Getting cursor unsuccessful\n");
        return;
    }
    // printf("%f\n", cursor);

    // float length;

    // printf("%f - %f\n", cursor, length);
    // printf("total_frames = %d\n", (int)total_frames);
    // printf("total_frames = %d\n", (int)frame_count);

    // printf("sample rate = %d\n", (int)p_decoder->outputSampleRate);
    // int song_len_in_sec = total_frames * 1000 / p_decoder->outputSampleRate;
    // printf("%d\n", song_len_in_sec);

    (void)p_input;
}

void init_file(char *audio_file) {
    result = ma_decoder_init_file(audio_file, NULL, &decoder);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Could not load file: %s\n", audio_file);
        return;
    }
    ma_data_source_set_looping(&decoder, MA_TRUE);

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

    if ((result = ma_data_source_get_length_in_seconds(&decoder, &sec_length) != MA_SUCCESS)) {
        fprintf(stderr, "Getting length unsuccessful\n");
        return;
    }

    if (ma_device_start(&device) != MA_SUCCESS) {
        fprintf(stderr, "Failed to start playback device\n");
        ma_device_uninit(&device);
        ma_decoder_uninit(&decoder);
        return;
    }
    // get_sec_length();
}


// void data_callback(ma_device* p_device, void* p_output, const void* p_input, ma_uint32 frame_count) {
//     ma_decoder *p_decoder = (ma_decoder *)
// }