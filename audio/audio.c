#include "../miniaudio/miniaudio.h"

#include <stdio.h>

static ma_engine engine;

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

void uninit_engine(void) {
    ma_engine_uninit(&engine);
}



// void data_callback(ma_device* p_device, void* p_output, const void* p_input, ma_uint32 frame_count) {
//     ma_decoder *p_decoder = (ma_decoder *)
// }