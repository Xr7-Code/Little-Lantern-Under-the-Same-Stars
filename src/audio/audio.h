#ifndef LL_AUDIO_H
#define LL_AUDIO_H

#include "../core/util.h"

void audio_init(int sample_rate);
void audio_shutdown(void);
void audio_update(float dt);
void audio_set_weather(float intensity);
void audio_set_time(float time_of_day);
void audio_play_note(float freq, float dur, float gain, int layer);
float audio_render_preview(float seconds, const char* wav_path);

#endif
