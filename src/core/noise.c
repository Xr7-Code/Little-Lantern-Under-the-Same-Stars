#include "noise.h"

static inline float hash_f32(uint32_t h) {
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return (float)(h & 0xFFFFFF) / 16777215.0f;
}

uint32_t noise_hash2(uint32_t seed, int32_t x, int32_t y) {
    uint32_t h = seed;
    h ^= (uint32_t)x * 0x9E3779B1u;
    h ^= (uint32_t)y * 0x85EBCA77u;
    return h;
}

uint32_t noise_hash3(uint32_t seed, int32_t x, int32_t y, int32_t z) {
    uint32_t h = seed;
    h ^= (uint32_t)x * 0x9E3779B1u;
    h ^= (uint32_t)y * 0x85EBCA77u;
    h ^= (uint32_t)z * 0xC2B2AE3Du;
    return h;
}

static inline float smooth_f(float t) { return t * t * (3.0f - 2.0f * t); }

float noise_value2(uint32_t seed, float x, float y) {
    int32_t xi = (int32_t)floorf(x), yi = (int32_t)floorf(y);
    float tx = smooth_f(x - (float)xi), ty = smooth_f(y - (float)yi);
    float v00 = hash_f32(noise_hash2(seed, xi, yi));
    float v10 = hash_f32(noise_hash2(seed, xi + 1, yi));
    float v01 = hash_f32(noise_hash2(seed, xi, yi + 1));
    float v11 = hash_f32(noise_hash2(seed, xi + 1, yi + 1));
    return ll_lerp(ll_lerp(v00, v10, tx), ll_lerp(v01, v11, tx), ty);
}

float noise_value3(uint32_t seed, float x, float y, float z) {
    int32_t xi = (int32_t)floorf(x), yi = (int32_t)floorf(y), zi = (int32_t)floorf(z);
    float tx = smooth_f(x - (float)xi), ty = smooth_f(y - (float)yi), tz = smooth_f(z - (float)zi);
    float v000 = hash_f32(noise_hash3(seed, xi, yi, zi));
    float v100 = hash_f32(noise_hash3(seed, xi + 1, yi, zi));
    float v010 = hash_f32(noise_hash3(seed, xi, yi + 1, zi));
    float v110 = hash_f32(noise_hash3(seed, xi + 1, yi + 1, zi));
    float v001 = hash_f32(noise_hash3(seed, xi, yi, zi + 1));
    float v101 = hash_f32(noise_hash3(seed, xi + 1, yi, zi + 1));
    float v011 = hash_f32(noise_hash3(seed, xi, yi + 1, zi + 1));
    float v111 = hash_f32(noise_hash3(seed, xi + 1, yi + 1, zi + 1));
    float a = ll_lerp(ll_lerp(v000, v100, tx), ll_lerp(v010, v110, tx), ty);
    float b = ll_lerp(ll_lerp(v001, v101, tx), ll_lerp(v011, v111, tx), ty);
    return ll_lerp(a, b, tz);
}

float noise_fbm2(uint32_t seed, float x, float y, int octaves, float lacunarity, float gain) {
    float amp = 0.5f, freq = 1.0f, sum = 0.0f, norm = 0.0f;
    for (int i = 0; i < octaves; i++) {
        sum += amp * noise_value2(seed + (uint32_t)i * 7919u, x * freq, y * freq);
        norm += amp;
        amp *= gain;
        freq *= lacunarity;
    }
    return sum / norm;
}

float noise_ridge2(uint32_t seed, float x, float y, int octaves) {
    float amp = 0.5f, freq = 1.0f, sum = 0.0f, norm = 0.0f;
    for (int i = 0; i < octaves; i++) {
        float n = noise_value2(seed + (uint32_t)i * 6151u, x * freq, y * freq);
        n = 1.0f - fabsf(n * 2.0f - 1.0f);
        sum += amp * n * n;
        norm += amp;
        amp *= 0.55f;
        freq *= 2.0f;
    }
    return sum / norm;
}
