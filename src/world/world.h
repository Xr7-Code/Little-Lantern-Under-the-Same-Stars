#ifndef LL_WORLD_H
#define LL_WORLD_H

#include "chunk.h"

typedef struct {
    uint32_t seed;
    WorldChunk* chunks[WORLD_CX][WORLD_CZ];
} WorldState;

WorldState* world_create(uint32_t seed);
void world_destroy(WorldState* w);

WorldChunk* world_chunk(WorldState* w, int cx, int cz, bool generate_if_missing);
bool world_in_bounds(int cx, int cz);

Material world_sub_get(WorldState* w, int x, int y, int z);
bool world_sub_set(WorldState* w, int x, int y, int z, Material m);
uint8_t world_light_get(WorldState* w, int x, int y, int z);
void world_fill_big(WorldState* w, int bx, int by, int bz, Material m);

typedef struct {
    int x, y, z;
    int nx, ny, nz;
    Material mat;
    float dist;
} RayHit;

bool world_raycast(WorldState* w, vec3 origin, vec3 dir, float max_dist, RayHit* hit);

#endif
