#include "chunk.h"

WorldChunk* chunk_create(int cx, int cz) {
    WorldChunk* c = calloc(1, sizeof(WorldChunk));
    if (!c) return NULL;
    c->cx = cx;
    c->cz = cz;
    c->mesh_dirty = true;
    return c;
}

void chunk_destroy(WorldChunk* c) {
    free(c);
}

typedef struct {
    uint8_t x, y, z, level;
} LightNode;

void chunk_light_compute(WorldChunk* c) {
    static LightNode queue[CHUNK_BX * CHUNK_BY * CHUNK_BZ];
    int head = 0, tail = 0;

    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++)
            for (int by = CHUNK_BY - 1; by >= 0; by--) {
                VoxelBlock2x2x2* b = &c->blocks[bx][by][bz];
                bool transparent = true;
                for (int i = 0; i < 8 && transparent; i++)
                    transparent = mat_is_transparent_to_light((Material)b->sub_materials[i]);
                if (!transparent) {
                    for (int yy = by; yy >= 0; yy--)
                        c->blocks[bx][yy][bz].light_level = 0;
                    break;
                }
                uint8_t emit = 0;
                for (int i = 0; i < 8; i++) {
                    uint8_t e = g_blocks[b->sub_materials[i]].light_emit;
                    if (e > emit) emit = e;
                }
                if (emit > 0) {
                    b->light_level = emit;
                    if (tail < (int)(sizeof(queue) / sizeof(queue[0]))) {
                        queue[tail++] = (LightNode){(uint8_t)bx, (uint8_t)by, (uint8_t)bz, emit};
                    }
                } else {
                    b->light_level = 15;
                    if (tail < (int)(sizeof(queue) / sizeof(queue[0]))) {
                        queue[tail++] = (LightNode){(uint8_t)bx, (uint8_t)by, (uint8_t)bz, 15};
                    }
                }
            }

    while (head < tail) {
        LightNode n = queue[head++];
        if (n.level <= 1) continue;
        static const int offs[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
        for (int d = 0; d < 6; d++) {
            int nx = n.x + offs[d][0], ny = n.y + offs[d][1], nz = n.z + offs[d][2];
            if (nx < 0 || ny < 0 || nz < 0 || nx >= CHUNK_BX || ny >= CHUNK_BY || nz >= CHUNK_BZ) continue;
            VoxelBlock2x2x2* nb = &c->blocks[nx][ny][nz];
            bool transparent = true;
            for (int i = 0; i < 8 && transparent; i++)
                transparent = mat_is_transparent_to_light((Material)nb->sub_materials[i]);
            if (!transparent) continue;
            uint8_t next = (uint8_t)(n.level - 1);
            if (nb->light_level >= next) continue;
            nb->light_level = next;
            if (tail < (int)(sizeof(queue) / sizeof(queue[0]))) {
                queue[tail++] = (LightNode){(uint8_t)nx, (uint8_t)ny, (uint8_t)nz, next};
            }
        }
    }
}

static bool big_all_transparent(const VoxelBlock2x2x2* b) {
    for (int i = 0; i < 8; i++)
        if (!mat_is_transparent_to_light((Material)b->sub_materials[i])) return false;
    return true;
}

uint8_t chunk_light_sample_sub(const WorldChunk* c, int sx, int sy, int sz) {
    if (sx < 0 || sy < 0 || sz < 0 || sx >= CHUNK_BX * SUB_PER_BIG || sy >= CHUNK_BY * SUB_PER_BIG ||
        sz >= CHUNK_BZ * SUB_PER_BIG)
        return 15;
    int bx = sx >> 1, by = sy >> 1, bz = sz >> 1;
    const VoxelBlock2x2x2* b = &c->blocks[bx][by][bz];
    if (!mat_is_transparent_to_light((Material)b->sub_materials[SUB_IDX(sx & 1, sy & 1, sz & 1)]))
        return b->light_level;
    if (big_is_uniform(b)) return b->light_level;
    if (by >= (int)c->heightmap[bx][bz]) return 15;
    uint8_t best = b->light_level;
    static const int offs[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
    for (int d = 0; d < 6; d++) {
        int nx = bx + offs[d][0], ny = by + offs[d][1], nz = bz + offs[d][2];
        if (nx < 0 || ny < 0 || nz < 0 || nx >= CHUNK_BX || ny >= CHUNK_BY || nz >= CHUNK_BZ) continue;
        const VoxelBlock2x2x2* nb = &c->blocks[nx][ny][nz];
        if (!big_all_transparent(nb)) continue;
        uint8_t l = (uint8_t)(nb->light_level > 0 ? nb->light_level - 1 : 0);
        if (l > best) best = l;
    }
    return best;
}
