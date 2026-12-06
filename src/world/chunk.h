#ifndef LL_CHUNK_H
#define LL_CHUNK_H

#include "../core/util.h"
#include "blocks.h"

#define SUB_IDX(sx, sy, sz) ((sy) * 4 + (sz) * 2 + (sx))

typedef struct {
    uint8_t sub_materials[8];
    uint8_t light_level;
    uint8_t flags;
} VoxelBlock2x2x2;

#define BLOCK_FLAG_EDITED (1u << 0)

typedef struct {
    int cx, cz;
    bool generated;
    bool mesh_dirty;
    uint16_t heightmap[CHUNK_BX][CHUNK_BZ];
    VoxelBlock2x2x2 blocks[CHUNK_BX][CHUNK_BY][CHUNK_BZ];
} WorldChunk;

WorldChunk* chunk_create(int cx, int cz);
void chunk_destroy(WorldChunk* c);

static inline VoxelBlock2x2x2* chunk_big(WorldChunk* c, int bx, int by, int bz) {
    if (bx < 0 || by < 0 || bz < 0 || bx >= CHUNK_BX || by >= CHUNK_BY || bz >= CHUNK_BZ) return NULL;
    return &c->blocks[bx][by][bz];
}

static inline bool big_is_uniform(const VoxelBlock2x2x2* b) {
    for (int i = 1; i < 8; i++)
        if (b->sub_materials[i] != b->sub_materials[0]) return false;
    return true;
}

void chunk_light_compute(WorldChunk* c);
uint8_t chunk_light_sample_sub(const WorldChunk* c, int sx, int sy, int sz);

#endif
