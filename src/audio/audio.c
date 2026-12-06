#include "audio.h"
#include "../core/noise.h"
#include <stdio.h>

#define MAX_VOICES 32
#define RAIN_BUF 4096

typedef struct {
    bool active;
    float freq;
    float t;
    float dur;
    float gain;
    int layer;
} Voice;

static struct {
    int sample_rate;
    double time;
    double step_time;
    int step;
    float weather;
    float time_of_day;
    Voice voices[MAX_VOICES];
    float rain_lp;
    float rain_phase;
} A;

static const float k_day_scale[8] = {261.63f, 293.66f, 329.63f, 392.0f, 440.0f, 523.25f, 587.33f, 659.26f};
static const float k_rain_scale[8] = {220.0f, 246.94f, 261.63f, 329.63f, 349.23f, 440.0f, 493.88f, 523.25f};

void audio_init(int sample_rate) {
    memset(&A, 0, sizeof(A));
    A.sample_rate = sample_rate;
    A.step_time = 0.42;
}

void audio_shutdown(void) {}

void audio_set_weather(float intensity) { A.weather = ll_clampf(intensity, 0, 1); }
void audio_set_time(float t) { A.time_of_day = t; }

static Voice* find_voice(void) {
    for (int i = 0; i < MAX_VOICES; i++)
        if (!A.voices[i].active) return &A.voices[i];
    return &A.voices[0];
}

void audio_play_note(float freq, float dur, float gain, int layer) {
    Voice* v = find_voice();
    v->active = true;
    v->freq = freq;
    v->t = 0;
    v->dur = dur;
    v->gain = gain;
    v->layer = layer;
}

static float voice_sample(const Voice* v) {
    if (v->t >= v->dur) return 0.0f;
    float env = expf(-3.2f * v->t / v->dur);
    float out = 0.0f;
    out += sinf(LL_TAU * v->freq * v->t) * 1.0f;
    out += sinf(LL_TAU * v->freq * 2.0f * v->t) * 0.35f;
    out += sinf(LL_TAU * v->freq * 3.0f * v->t) * 0.12f;
    out += sinf(LL_TAU * (v->freq * 1.003f) * v->t) * 0.25f;
    return out * 0.32f * env * v->gain;
}

static void schedule_step(void) {
    bool night = A.time_of_day < 0.22f || A.time_of_day > 0.80f;
    int pattern = (int)(A.step * 7) % 8;
    if (A.weather < 0.5f) {
        float f = k_day_scale[pattern];
        audio_play_note(f, 1.4f, night ? 0.22f : 0.34f, 0);
        if (A.step % 4 == 0) audio_play_note(f * 0.5f, 2.2f, 0.18f, 0);
        if (A.step % 8 == 3) audio_play_note(k_day_scale[(pattern + 3) % 8], 0.9f, 0.2f, 0);
    } else {
        float f = k_rain_scale[pattern];
        audio_play_note(f * 0.5f, 2.8f, 0.20f, 1);
        if (A.step % 2 == 0) audio_play_note(f, 2.0f, 0.12f, 1);
    }
    A.step++;
}

static float rain_sample(float dt) {
    float white = (float)(noise_hash2(0xDA7Au, (int)(A.time * 4321.0), (int)(A.rain_phase * 1000.0f)) % 1000) / 500.0f - 1.0f;
    A.rain_lp = ll_lerp(A.rain_lp, white, 0.08f);
    A.rain_phase += dt;
    return A.rain_lp * 0.5f;
}

void audio_update(float dt) {
    A.time += dt;
    if (A.time >= A.step_time * (double)A.step) schedule_step();
    for (int i = 0; i < MAX_VOICES; i++)
        if (A.voices[i].active) {
            A.voices[i].t += dt;
            if (A.voices[i].t >= A.voices[i].dur) A.voices[i].active = false;
        }
}

float audio_render_preview(float seconds, const char* wav_path) {
    int n = (int)(seconds * (float)A.sample_rate);
    float* mix = calloc((size_t)n, sizeof(float));
    if (!mix) return -1.0f;
    double saved_time = A.time;
    int saved_step = A.step;
    A.time = 0;
    A.step = 0;
    for (int i = 0; i < n; i++) {
        float dt = 1.0f / (float)A.sample_rate;
        audio_update(dt);
        float s = 0.0f;
        for (int v = 0; v < MAX_VOICES; v++)
            if (A.voices[v].active) s += voice_sample(&A.voices[v]);
        s += rain_sample(dt) * A.weather * 0.6f;
        mix[i] = s;
    }
    A.time = saved_time;
    A.step = saved_step;

    FILE* f = fopen(wav_path, "wb");
    if (!f) {
        free(mix);
        return -1.0f;
    }
    uint32_t data_size = (uint32_t)n * 2u;
    uint32_t chunk = 16, fmt = 1, channels = 1, rate = (uint32_t)A.sample_rate, bits = 16;
    fwrite("RIFF", 1, 4, f);
    uint32_t riff = 36 + data_size;
    fwrite(&riff, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&chunk, 4, 1, f);
    fwrite(&fmt, 4, 1, f);
    fwrite(&channels, 4, 1, f);
    fwrite(&rate, 4, 1, f);
    uint32_t byte_rate = rate * 2;
    fwrite(&byte_rate, 4, 1, f);
    uint16_t align = 2;
    fwrite(&align, 2, 1, f);
    fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&data_size, 4, 1, f);
    for (int i = 0; i < n; i++) {
        int16_t s = (int16_t)ll_clampf(mix[i] * 20000.0f, -32768.0f, 32767.0f);
        fwrite(&s, 2, 1, f);
    }
    fclose(f);
    free(mix);
    return seconds;
}
