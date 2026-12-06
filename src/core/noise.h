#ifndef LL_NOISE_H
#define LL_NOISE_H

#include "../core/util.h"

uint32_t noise_hash2(uint32_t seed, int32_t x, int32_t y);
uint32_t noise_hash3(uint32_t seed, int32_t x, int32_t y, int32_t z);
float noise_value2(uint32_t seed, float x, float y);
float noise_value3(uint32_t seed, float x, float y, float z);
float noise_fbm2(uint32_t seed, float x, float y, int octaves, float lacunarity, float gain);
float noise_ridge2(uint32_t seed, float x, float y, int octaves);

#endif
