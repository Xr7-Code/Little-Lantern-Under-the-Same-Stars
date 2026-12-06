#include "world.h"
#include "../gen/terrain.h"

WorldState* world_create(uint32_t seed) {
    WorldState* w = calloc(1, sizeof(WorldState));
    if (!w) return NULL;
    w->seed = seed;
    return w;
}

void world_destroy(WorldState* w) {
    if (!w) return;
    for (int cx = 0; cx < WORLD_CX; cx++)
        for (int cz = 0; cz < WORLD_CZ; cz++)
            if (w->chunks[cx][cz]) chunk_destroy(w->chunks[cx][cz]);
    free(w);
}

bool world_in_bounds(int cx, int cz) {
    return cx >= 0 && cz >= 0 && cx < WORLD_CX && cz < WORLD_CZ;
}

WorldChunk* world_chunk(WorldState* w, int cx, int cz, bool generate_if_missing) {
    if (!world_in_bounds(cx, cz)) return NULL;
    WorldChunk* c = w->chunks[cx][cz];
    if (!c && generate_if_missing) {
        c = chunk_create(cx, cz);
        if (!c) return NULL;
        w->chunks[cx][cz] = c;
        terrain_generate_chunk(w, c);
    }
    return c;
}

static WorldChunk* sub_chunk(WorldState* w, int x, int z) {
    if (x < 0 || z < 0 || x >= WORLD_SUB_X || z >= WORLD_SUB_Z) return NULL;
    return world_chunk(w, x / (CHUNK_BX * SUB_PER_BIG), z / (CHUNK_BZ * SUB_PER_BIG), true);
}

Material world_sub_get(WorldState* w, int x, int y, int z) {
    if (y < 0) return MAT_STONE;
    if (y >= WORLD_SUB_Y) return MAT_AIR;
    WorldChunk* c = sub_chunk(w, x, z);
    if (!c) return MAT_AIR;
    return (Material)c->blocks[(x >> 1) & (CHUNK_BX - 1)][y >> 1][(z >> 1) & (CHUNK_BZ - 1)]
        .sub_materials[SUB_IDX(x & 1, y & 1, z & 1)];
}

bool world_sub_set(WorldState* w, int x, int y, int z, Material m) {
    if (y < 0 || y >= WORLD_SUB_Y) return false;
    WorldChunk* c = sub_chunk(w, x, z);
    if (!c) return false;
    int lx = (x >> 1) & (CHUNK_BX - 1), ly = y >> 1, lz = (z >> 1) & (CHUNK_BZ - 1);
    VoxelBlock2x2x2* b = &c->blocks[lx][ly][lz];
    if (b->sub_materials[SUB_IDX(x & 1, y & 1, z & 1)] == (uint8_t)m) return false;
    b->sub_materials[SUB_IDX(x & 1, y & 1, z & 1)] = (uint8_t)m;
    b->flags |= BLOCK_FLAG_EDITED;
    chunk_light_compute(c);
    c->mesh_dirty = true;
    int sxb = lx == 0 ? -1 : (lx == CHUNK_BX - 1 ? 1 : 0);
    int szb = lz == 0 ? -1 : (lz == CHUNK_BZ - 1 ? 1 : 0);
    if (sxb) {
        WorldChunk* n = world_chunk(w, c->cx + sxb, c->cz, false);
        if (n) n->mesh_dirty = true;
    }
    if (szb) {
        WorldChunk* n = world_chunk(w, c->cx, c->cz + szb, false);
        if (n) n->mesh_dirty = true;
    }
    if (sxb && szb) {
        WorldChunk* n = world_chunk(w, c->cx + sxb, c->cz + szb, false);
        if (n) n->mesh_dirty = true;
    }
    return true;
}

uint8_t world_light_get(WorldState* w, int x, int y, int z) {
    if (y < 0) return 0;
    if (y >= WORLD_SUB_Y) return 15;
    WorldChunk* c = sub_chunk(w, x, z);
    if (!c) return 15;
    return chunk_light_sample_sub(c, x & (CHUNK_BX * SUB_PER_BIG - 1), y, z & (CHUNK_BZ * SUB_PER_BIG - 1));
}

void world_fill_big(WorldState* w, int bx, int by, int bz, Material m) {
    if (by < 0 || by >= CHUNK_BY) return;
    WorldChunk* c = sub_chunk(w, bx * SUB_PER_BIG, bz * SUB_PER_BIG);
    if (!c) return;
    int lx = bx & (CHUNK_BX - 1), lz = bz & (CHUNK_BZ - 1);
    VoxelBlock2x2x2* b = &c->blocks[lx][by][lz];
    for (int i = 0; i < 8; i++) b->sub_materials[i] = (uint8_t)m;
}

bool world_raycast(WorldState* w, vec3 origin, vec3 dir, float max_dist, RayHit* hit) {
    dir = vec3_norm(dir);
    if (fabsf(dir.x) < 1e-6f && fabsf(dir.y) < 1e-6f && fabsf(dir.z) < 1e-6f) return false;
    int x = (int)floorf(origin.x), y = (int)floorf(origin.y), z = (int)floorf(origin.z);
    int step_x = dir.x > 0 ? 1 : -1, step_y = dir.y > 0 ? 1 : -1, step_z = dir.z > 0 ? 1 : -1;
    float t_delta_x = dir.x != 0 ? fabsf(1.0f / dir.x) : 1e30f;
    float t_delta_y = dir.y != 0 ? fabsf(1.0f / dir.y) : 1e30f;
    float t_delta_z = dir.z != 0 ? fabsf(1.0f / dir.z) : 1e30f;
    float t_max_x = dir.x != 0
        ? (dir.x > 0 ? (float)(x + 1) - origin.x : origin.x - (float)x) * t_delta_x
        : 1e30f;
    float t_max_y = dir.y != 0
        ? (dir.y > 0 ? (float)(y + 1) - origin.y : origin.y - (float)y) * t_delta_y
        : 1e30f;
    float t_max_z = dir.z != 0
        ? (dir.z > 0 ? (float)(z + 1) - origin.z : origin.z - (float)z) * t_delta_z
        : 1e30f;
    int nx = 0, ny = 0, nz = 0;
    float t = 0.0f;
    for (int i = 0; i < 4096 && t <= max_dist; i++) {
        Material m = world_sub_get(w, x, y, z);
        if (m != MAT_AIR && !mat_is_liquid(m)) {
            hit->x = x;
            hit->y = y;
            hit->z = z;
            hit->nx = nx;
            hit->ny = ny;
            hit->nz = nz;
            hit->mat = m;
            hit->dist = t;
            return true;
        }
        if (t_max_x < t_max_y && t_max_x < t_max_z) {
            x += step_x;
            t = t_max_x;
            t_max_x += t_delta_x;
            nx = -step_x; ny = 0; nz = 0;
        } else if (t_max_y < t_max_z) {
            y += step_y;
            t = t_max_y;
            t_max_y += t_delta_y;
            nx = 0; ny = -step_y; nz = 0;
        } else {
            z += step_z;
            t = t_max_z;
            t_max_z += t_delta_z;
            nx = 0; ny = 0; nz = -step_z;
        }
        if (y < 0 || y >= WORLD_SUB_Y) return false;
    }
    return false;
}
