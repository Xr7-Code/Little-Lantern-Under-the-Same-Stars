#include "terrain.h"
#include "trees.h"
#include "../core/noise.h"

#define TERRAIN_SNOWLINE_SEED 0x5047u
#define TERRAIN_SEED_CRAG 0x3E9D7A11u

void terrain_column(WorldState* w, int bx, int bz, ColumnInfo* out) {
    uint32_t seed = w->seed;
    float fx = (float)bx, fz = (float)bz;

    float hills = (noise_fbm2(seed ^ TERRAIN_SEED_H, fx * 0.014f, fz * 0.014f, 4, 2.0f, 0.5f) - 0.5f) * 2.0f;
    float mount_mask = ll_smoothstep(0.60f, 0.78f, noise_fbm2(seed ^ TERRAIN_SEED_MASK, fx * 0.0028f, fz * 0.0028f, 3, 2.0f, 0.5f));
    mount_mask *= mount_mask;
    float ridge = noise_ridge2(seed ^ TERRAIN_SEED_MOUNTAIN, fx * 0.010f, fz * 0.010f, 5);
    ridge = powf(ll_clampf((ridge - 0.50f) / 0.50f, 0.0f, 1.0f), 1.6f);
    float crag = noise_fbm2(seed ^ TERRAIN_SEED_CRAG, fx * 0.028f, fz * 0.028f, 3, 2.0f, 0.5f) - 0.5f;
    float mountains = ridge * 145.0f * mount_mask + crag * 9.0f * mount_mask;
    float valley = ll_smoothstep(0.62f, 0.30f, noise_fbm2(seed ^ TERRAIN_SEED_VALLEY, fx * 0.0045f, fz * 0.0045f, 3, 2.0f, 0.5f));

    float dcx = fx - (WORLD_CX * CHUNK_BX) * 0.5f;
    float dcz = fz - (WORLD_CZ * CHUNK_BZ) * 0.5f;
    float dist = sqrtf(dcx * dcx + dcz * dcz) / ((WORLD_CX * CHUNK_BX) * 0.5f);
    float rim_t = ll_smoothstep(0.78f, 1.06f, dist);
    float rim_ridge = noise_ridge2(seed ^ 0x9E7D7C3Bu, fx * 0.012f, fz * 0.012f, 4);
    rim_ridge = powf(ll_clampf((rim_ridge - 0.48f) / 0.52f, 0.0f, 1.0f), 1.3f);
    float rim = rim_t * rim_t * (16.0f + 74.0f * rim_ridge);

    float hf = 46.0f + hills * (8.0f - 5.0f * valley) + mountains + rim;
    float lake = ll_smoothstep(0.52f, 0.92f, valley) * (1.0f - mount_mask);
    hf = ll_lerp(hf, 32.5f, lake);
    if (valley > 0.4f) hf -= (hf - 40.0f) * (valley - 0.4f) * 1.1f;

    float r = fabsf(noise_fbm2(seed ^ TERRAIN_SEED_RIVER, fx * 0.0045f, fz * 0.0045f, 3, 2.0f, 0.5f) - 0.5f);
    float river_strength = 1.0f - ll_smoothstep(0.004f, 0.020f, r);
    bool river = false;
    if (river_strength > 0.0f && dist < 0.75f && hf < 60.0f) {
        float target = (float)TERRAIN_SEA_BIG - 2.0f + river_strength * 1.5f;
        hf = ll_lerp(hf, target, river_strength * ll_clampf((60.0f - hf) / 16.0f, 0.0f, 1.0f));
        river = river_strength > 0.55f;
    }

    int h = ll_clampi((int)floorf(hf), 6, CHUNK_BY - 8);

    float temp = noise_fbm2(seed ^ TERRAIN_SEED_TEMP, fx * 0.0016f, fz * 0.0016f, 3, 2.0f, 0.5f);
    float moist = noise_fbm2(seed ^ TERRAIN_SEED_MOIST, fx * 0.0019f, fz * 0.0019f, 3, 2.0f, 0.5f);
    temp -= (float)(h - 46) * 0.005f;
    if (temp < 0.0f) temp = 0.0f;

    Biome biome;
    if (h <= TERRAIN_SEA_BIG + 1)
        biome = temp < 0.24f ? BIOME_SNOW : BIOME_BEACH;
    else if (h > 56)
        biome = BIOME_MOUNTAIN;
    else if (temp < 0.30f)
        biome = BIOME_SNOW;
    else if (moist > 0.58f)
        biome = temp < 0.55f ? BIOME_FOREST_PINE : BIOME_FOREST_OAK;
    else if (moist > 0.46f)
        biome = BIOME_FOREST_OAK;
    else
        biome = BIOME_MEADOW;

    int snow_jitter = (int)(noise_hash2(seed ^ TERRAIN_SNOWLINE_SEED, bx >> 3, bz >> 3) % 7)
                    + (int)(noise_hash2(seed ^ TERRAIN_SNOWLINE_SEED ^ 0x77u, bx >> 1, bz >> 1) % 3);
    float high_mask = mount_mask > rim_t ? mount_mask : rim_t;

    out->height = h;
    out->snowline = (int)(64.0f + 26.0f * (1.0f - high_mask)) + snow_jitter;
    out->biome = biome;
    out->temp = temp;
    out->moist = moist;
    out->river = river;
}

static Material top_block_for(const ColumnInfo* ci, WorldState* w, int bx, int bz) {
    uint32_t seed = w->seed ^ TERRAIN_SEED_PATCH;
    if (ci->biome == BIOME_SNOW) return MAT_SNOW;
    if (ci->biome == BIOME_MOUNTAIN) {
        if (ci->height >= ci->snowline) return MAT_SNOW;
        if (noise_hash2(seed, bx, bz) % 11 == 0) return MAT_MOSS_STONE;
        if (noise_hash2(seed, bx + 7, bz - 3) % 13 == 0) return MAT_GRAVEL;
        return MAT_STONE;
    }
    if (ci->biome == BIOME_BEACH) return MAT_SAND;
    if (ci->river && ci->height <= TERRAIN_SEA_BIG) return MAT_SAND;
    if (ci->height <= TERRAIN_SEA_BIG + 1) return MAT_SAND;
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
                    int depth = ci->height - by;
                    (void)depth;
                    if (ci->biome == BIOME_BEACH) {
                        m = MAT_SAND;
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

    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++)
            for (int by = 0; by < CHUNK_BY; by++) {
                VoxelBlock2x2x2* b = &c->blocks[bx][by][bz];
                if (b->sub_materials[0] == MAT_AIR)
                    for (int i = 1; i < 8; i++) b->sub_materials[i] = MAT_AIR;
            }

    chunk_light_compute(c);
    c->generated = true;
    c->mesh_dirty = true;
}
