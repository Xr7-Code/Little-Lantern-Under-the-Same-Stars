#include "terrain.h"
#include "trees.h"
#include "../core/noise.h"
#include <math.h>

#define TERRAIN_SEED_WARP_X 0x1A2B3C4Du
#define TERRAIN_SEED_WARP_Z 0x5D6E7F80u
#define TERRAIN_SEED_RIM 0x9E7D7C3Bu
#define TERRAIN_SNOWLINE_SEED 0x5047u

#define TERRAIN_WORLD_SPAN (WORLD_CX * CHUNK_BX)

static float valley_factor(int bx, int bz, uint32_t seed);

/* Base elevation without hydrology: continent, hills, mountain ranges, border range. */
static float terrain_raw(WorldState* w, int bx, int bz, float* out_range) {
    uint32_t seed = w->seed;
    float fx = (float)bx, fz = (float)bz;

    float wx = fx + 52.0f * (noise_fbm2(seed ^ TERRAIN_SEED_WARP_X, fx * 0.0045f, fz * 0.0045f, 2, 2.0f, 0.5f) - 0.5f) * 2.0f;
    float wz = fz + 52.0f * (noise_fbm2(seed ^ TERRAIN_SEED_WARP_Z, fx * 0.0045f, fz * 0.0045f, 2, 2.0f, 0.5f) - 0.5f) * 2.0f;

    float hills = (noise_fbm2(seed ^ TERRAIN_SEED_H, fx * 0.011f, fz * 0.011f, 4, 2.0f, 0.5f) - 0.5f) * 2.0f;
    float range = ll_smoothstep(0.46f, 0.72f, noise_fbm2(seed ^ TERRAIN_SEED_MASK, wx * 0.0025f, wz * 0.0025f, 3, 2.0f, 0.5f));
    if (out_range) *out_range = range;
    float ridge = noise_ridge2(seed ^ TERRAIN_SEED_MOUNTAIN, wx * 0.0062f, wz * 0.0062f, 5);
    ridge = powf(ll_clampf((ridge - 0.42f) / 0.58f, 0.0f, 1.0f), 1.7f);
    float mountains = ridge * 138.0f * (range * range);

    float dcx = fx - (TERRAIN_WORLD_SPAN) * 0.5f;
    float dcz = fz - (WORLD_CZ * CHUNK_BZ) * 0.5f;
    float dist = sqrtf(dcx * dcx + dcz * dcz) / ((TERRAIN_WORLD_SPAN) * 0.5f);
    float rim_t = ll_smoothstep(0.80f, 1.06f, dist);
    float rim_ridge = noise_ridge2(seed ^ TERRAIN_SEED_RIM, fx * 0.011f, fz * 0.011f, 4);
    rim_ridge = powf(ll_clampf((rim_ridge - 0.45f) / 0.55f, 0.0f, 1.0f), 1.4f);
    float rim = rim_t * rim_t * (18.0f + 78.0f * rim_ridge);

    return 46.0f + hills * (8.0f - 5.0f * valley_factor(bx, bz, seed)) + mountains + rim;
}

static float valley_factor(int bx, int bz, uint32_t seed) {
    float fx = (float)bx, fz = (float)bz;
    return ll_smoothstep(0.62f, 0.30f, noise_fbm2(seed ^ TERRAIN_SEED_VALLEY, fx * 0.0045f, fz * 0.0045f, 3, 2.0f, 0.5f));
}

void terrain_column(WorldState* w, int bx, int bz, ColumnInfo* out) {
    uint32_t seed = w->seed;
    float fx = (float)bx, fz = (float)bz;

    float range_raw = 0.0f;
    float h_c = terrain_raw(w, bx, bz, &range_raw);
    float h_n = terrain_raw(w, bx, bz - 1, NULL);
    float h_s = terrain_raw(w, bx, bz + 1, NULL);
    float h_w = terrain_raw(w, bx - 1, bz, NULL);
    float h_e = terrain_raw(w, bx + 1, bz, NULL);
    float slope = (fabsf(h_c - h_n) + fabsf(h_c - h_s) + fabsf(h_c - h_w) + fabsf(h_c - h_e)) * 0.25f;
    float hf = (h_c * 4.0f + h_n + h_s + h_w + h_e) / 8.0f;

    float valley = valley_factor(bx, bz, seed);

    float lake = ll_smoothstep(0.52f, 0.92f, valley) * (1.0f - range_raw);
    hf = ll_lerp(hf, 32.5f, lake);
    if (valley > 0.4f) hf -= (hf - 40.0f) * (valley - 0.4f) * 1.1f;

    float r = fabsf(noise_fbm2(seed ^ TERRAIN_SEED_RIVER, fx * 0.0045f, fz * 0.0045f, 3, 2.0f, 0.5f) - 0.5f);
    float river_strength = 1.0f - ll_smoothstep(0.004f, 0.020f, r);
    bool river = false;
    float dist = sqrtf((fx - TERRAIN_WORLD_SPAN * 0.5f) * (fx - TERRAIN_WORLD_SPAN * 0.5f)
                     + (fz - TERRAIN_WORLD_SPAN * 0.5f) * (fz - TERRAIN_WORLD_SPAN * 0.5f))
               / (TERRAIN_WORLD_SPAN * 0.5f);
    if (river_strength > 0.0f && dist < 0.75f && hf < 60.0f) {
        float target = (float)TERRAIN_SEA_BIG - 2.0f + river_strength * 1.5f;
        hf = ll_lerp(hf, target, river_strength * ll_clampf((60.0f - hf) / 16.0f, 0.0f, 1.0f));
        river = river_strength > 0.55f;
    }

    int h = ll_clampi((int)floorf(hf), 6, CHUNK_BY - 8);

    float lat = (fz - TERRAIN_WORLD_SPAN * 0.5f) / (TERRAIN_WORLD_SPAN * 0.5f);
    float temp_base = noise_fbm2(seed ^ TERRAIN_SEED_TEMP, fx * 0.0016f, fz * 0.0016f, 3, 2.0f, 0.5f) - lat * 0.10f;
    float temp = temp_base - (float)(h - 46) * 0.005f;
    if (temp < 0.0f) temp = 0.0f;
    float moist = noise_fbm2(seed ^ TERRAIN_SEED_MOIST, fx * 0.0019f, fz * 0.0019f, 3, 2.0f, 0.5f)
                + (46.0f - (float)h) * 0.002f;
    if (moist < 0.0f) moist = 0.0f;
    if (moist > 1.0f) moist = 1.0f;

    Biome biome;
    if (h <= TERRAIN_SEA_BIG + 1)
        biome = temp < 0.24f ? BIOME_SNOW : BIOME_BEACH;
    else if (slope >= 5.0f || h > 62)
        biome = BIOME_MOUNTAIN;
    else if (temp < 0.30f)
        biome = BIOME_SNOW;
    else if (moist > 0.58f)
        biome = temp < 0.55f ? BIOME_FOREST_PINE : BIOME_FOREST_OAK;
    else if (moist > 0.46f)
        biome = BIOME_FOREST_OAK;
    else
        biome = BIOME_MEADOW;

    int snow_jitter = (int)(noise_hash2(seed ^ TERRAIN_SNOWLINE_SEED, bx >> 3, bz >> 3) % 9)
                    + (int)(noise_hash2(seed ^ TERRAIN_SNOWLINE_SEED ^ 0x77u, bx >> 1, bz >> 1) % 5) - 6;
    int snowline = 46 + (int)((temp_base - 0.26f) * 200.0f) + snow_jitter;
    if (snowline < 58) snowline = 58;
    if (snowline > 150) snowline = 150;

    out->height = h;
    out->snowline = snowline;
    out->biome = biome;
    out->temp = temp;
    out->moist = moist;
    out->slope = slope;
    out->river = river;
}

static Material top_block_for(const ColumnInfo* ci, WorldState* w, int bx, int bz) {
    uint32_t seed = w->seed ^ TERRAIN_SEED_PATCH;
    if (ci->height < TERRAIN_SEA_BIG) {
        if (ci->height >= TERRAIN_SEA_BIG - 3) return MAT_SAND;
        if (noise_hash2(seed, bx, bz) % 7 == 0) return MAT_GRAVEL;
        if (noise_hash2(seed ^ 0x51u, bx, bz) % 11 == 0) return MAT_CLAY;
        return MAT_STONE;
    }
    if (ci->height <= TERRAIN_SEA_BIG + 1) return MAT_SAND;
    if (ci->biome == BIOME_SNOW) return MAT_SNOW;
    if (ci->biome == BIOME_MOUNTAIN) {
        if (ci->height >= ci->snowline) return MAT_SNOW;
        if (ci->slope > 3.2f) return MAT_STONE;
        if (noise_hash2(seed, bx, bz) % 11 == 0) return MAT_MOSS_STONE;
        if (noise_hash2(seed, bx + 7, bz - 3) % 13 == 0) return MAT_GRAVEL;
        return MAT_STONE;
    }
    if (ci->slope > 3.2f) return MAT_STONE;
    if (ci->slope > 2.4f && noise_hash2(seed ^ 0x6F7u, bx, bz) % 3 == 0) return MAT_GRAVEL;
    if (noise_hash2(seed ^ 0x5A5Au, bx, bz) % 23 == 0) return MAT_PATH;
    if (noise_hash2(seed ^ 0xC1A7u, bx, bz) % 31 == 0) return MAT_CLAY;
    return MAT_GRASS;
}

void terrain_generate_chunk(WorldState* w, WorldChunk* c) {
    ColumnInfo cols[CHUNK_BX][CHUNK_BZ];
    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++) {
            int wbx = c->cx * CHUNK_BX + bx;
            int wbz = c->cz * CHUNK_BZ + bz;
            terrain_column(w, wbx, wbz, &cols[bx][bz]);
        }

    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++) {
            ColumnInfo* ci = &cols[bx][bz];
            int wbx = c->cx * CHUNK_BX + bx;
            int wbz = c->cz * CHUNK_BZ + bz;
            c->heightmap[bx][bz] = (uint16_t)ci->height;

            for (int by = 0; by <= ci->height; by++) {
                Material m;
                if (by == ci->height) {
                    m = top_block_for(ci, w, wbx, wbz);
                } else if (by >= ci->height - 3) {
                    if (ci->height <= TERRAIN_SEA_BIG + 1) {
                        m = MAT_SAND;
                    } else if (ci->biome == BIOME_MOUNTAIN || ci->slope > 3.2f) {
                        m = MAT_STONE;
                    } else {
                        m = MAT_DIRT;
                    }
                } else if (by < 18) {
                    m = MAT_DEEP_STONE;
                } else {
                    m = MAT_STONE;
                    if (noise_hash2(w->seed ^ TERRAIN_SEED_PATCH ^ 0x77, wbx * 3 + by, wbz * 5 - by) % 37 == 0)
                        m = MAT_GRAVEL;
                }
                world_fill_big(w, wbx, by, wbz, m);
            }

            if (ci->height < TERRAIN_SEA_BIG) {
                for (int by = ci->height + 1; by <= TERRAIN_SEA_BIG; by++) {
                    if (by == TERRAIN_SEA_BIG && ci->temp < 0.28f)
                        world_fill_big(w, wbx, by, wbz, MAT_ICE);
                    else
                        world_fill_big(w, wbx, by, wbz, MAT_WATER);
                }
            }
        }

    trees_decorate(w, c);
    vegetation_decorate(w, c, cols);

    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++)
            for (int by = 0; by < CHUNK_BY; by++) {
                VoxelBlock2x2x2* b = &c->blocks[bx][by][bz];
                bool any_sub = false;
                for (int i = 0; i < 8 && !any_sub; i++)
                    if (b->sub_materials[i] != MAT_AIR) any_sub = true;
                if (!any_sub)
                    for (int i = 0; i < 8; i++) b->sub_materials[i] = MAT_AIR;
            }

    chunk_light_compute(c);
    c->generated = true;
    c->mesh_dirty = true;
}
