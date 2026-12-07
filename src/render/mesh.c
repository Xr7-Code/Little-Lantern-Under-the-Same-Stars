#include "mesh.h"
#include "atlas.h"

void mesh_buffer_init(MeshBuffer* b) {
    b->vertices = NULL;
    b->indices = NULL;
    b->vertex_count = 0;
    b->index_count = 0;
    b->cap_vertices = 0;
    b->cap_indices = 0;
}

void mesh_buffer_free(MeshBuffer* b) {
    free(b->vertices);
    free(b->indices);
    mesh_buffer_init(b);
}

void mesh_buffer_reset(MeshBuffer* b) {
    b->vertex_count = 0;
    b->index_count = 0;
}

static void buf_reserve(MeshBuffer* b, int extra_verts, int extra_indices) {
    if (b->vertex_count + extra_verts > b->cap_vertices) {
        int newcap = b->cap_vertices ? b->cap_vertices * 2 : 1024;
        while (newcap < b->vertex_count + extra_verts) newcap *= 2;
        b->vertices = realloc(b->vertices, sizeof(float) * 7 * (size_t)newcap);
        b->cap_vertices = newcap;
    }
    if (b->index_count + extra_indices > b->cap_indices) {
        int newcap = b->cap_indices ? b->cap_indices * 2 : 2048;
        while (newcap < b->index_count + extra_indices) newcap *= 2;
        b->indices = realloc(b->indices, sizeof(uint32_t) * (size_t)newcap);
        b->cap_indices = newcap;
    }
}

void emit_quad_shades(MeshBuffer* b, const float p[4][3], const float uv[4][2], const float shade[4], int face) {
    buf_reserve(b, 4, 6);
    int base = b->vertex_count;
    for (int i = 0; i < 4; i++) {
        float* v = &b->vertices[(size_t)(base + i) * 7];
        v[0] = p[i][0];
        v[1] = p[i][1];
        v[2] = p[i][2];
        v[3] = uv[i][0];
        v[4] = uv[i][1];
        v[5] = shade[i];
        v[6] = (float)face;
    }
    uint32_t* idx = &b->indices[b->index_count];
    if (shade[0] + shade[2] > shade[1] + shade[3]) {
        idx[0] = (uint32_t)base + 1;
        idx[1] = (uint32_t)base + 2;
        idx[2] = (uint32_t)base + 3;
        idx[3] = (uint32_t)base + 1;
        idx[4] = (uint32_t)base + 3;
        idx[5] = (uint32_t)base;
    } else {
        idx[0] = (uint32_t)base;
        idx[1] = (uint32_t)base + 1;
        idx[2] = (uint32_t)base + 2;
        idx[3] = (uint32_t)base;
        idx[4] = (uint32_t)base + 2;
        idx[5] = (uint32_t)base + 3;
    }
    b->vertex_count += 4;
    b->index_count += 6;
}

void emit_quad(MeshBuffer* b, const float p[4][3], const float uv[4][2], float shade, int face) {
    float s[4] = {shade, shade, shade, shade};
    emit_quad_shades(b, p, uv, s, face);
}

typedef struct {
    WorldState* w;
    WorldChunk* c;
    int base_x, base_y, base_z;
} MeshCtx;

static Material sub_at(MeshCtx* ctx, int sx, int sy, int sz) {
    if (sy < 0) return MAT_STONE;
    if (sy >= WORLD_SUB_Y) return MAT_AIR;
    int wx = ctx->base_x + sx, wy = sy, wz = ctx->base_z + sz;
    int lx = wx - ctx->c->cx * CHUNK_BX * SUB_PER_BIG;
    int lz = wz - ctx->c->cz * CHUNK_BZ * SUB_PER_BIG;
    if (lx >= 0 && lz >= 0 && lx < CHUNK_BX * SUB_PER_BIG && lz < CHUNK_BZ * SUB_PER_BIG) {
        return (Material)ctx->c->blocks[lx >> 1][wy >> 1][lz >> 1].sub_materials[SUB_IDX(lx & 1, wy & 1, lz & 1)];
    }
    return world_sub_get(ctx->w, wx, wy, wz);
}

static uint8_t light_at(MeshCtx* ctx, int sx, int sy, int sz) {
    int wx = ctx->base_x + sx, wy = sy, wz = ctx->base_z + sz;
    int lx = wx - ctx->c->cx * CHUNK_BX * SUB_PER_BIG;
    int lz = wz - ctx->c->cz * CHUNK_BZ * SUB_PER_BIG;
    if (lx >= 0 && lz >= 0 && lx < CHUNK_BX * SUB_PER_BIG && lz < CHUNK_BZ * SUB_PER_BIG) {
        if (wy < 0) return 0;
        return chunk_light_sample_sub(ctx->c, lx, wy, lz);
    }
    return world_light_get(ctx->w, wx, wy, wz);
}

static const int k_face_normal[6][3] = {
    {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
};
static const float k_face_shade[6] = {0.74f, 0.74f, 1.0f, 0.45f, 0.86f, 0.86f};
static const float k_ao_mult[4] = {0.45f, 0.65f, 0.82f, 1.0f};

static void face_ao(MeshCtx* ctx, int face, const int base[3], int size, const float p[4][3], float ao_out[4]) {
    const int* n = k_face_normal[face];
    int t1 = n[0] == 0 ? 0 : 1;
    int t2 = n[2] == 0 ? 2 : 1;
    int ta[2] = {t1, t2};
    int pn[3] = {base[0], base[1], base[2]};
    for (int a = 0; a < 3; a++)
        if (n[a] != 0) pn[a] = n[a] > 0 ? base[a] + size : base[a] - 1;
    for (int vi = 0; vi < 4; vi++) {
        int q[2], ina[2];
        for (int k = 0; k < 2; k++) {
            int a = ta[k];
            int cpos = (int)p[vi][a];
            int o = cpos > base[a] + size / 2 ? 1 : -1;
            ina[k] = o > 0 ? base[a] + size - 1 : base[a];
            q[k] = o > 0 ? base[a] + size : base[a] - 1;
        }
        int s1[3] = {pn[0], pn[1], pn[2]};
        int s2[3] = {pn[0], pn[1], pn[2]};
        int sc[3] = {pn[0], pn[1], pn[2]};
        s1[ta[0]] = q[0];
        s1[ta[1]] = ina[1];
        s2[ta[0]] = ina[0];
        s2[ta[1]] = q[1];
        sc[ta[0]] = q[0];
        sc[ta[1]] = q[1];
        bool b1 = mat_is_opaque(sub_at(ctx, s1[0], s1[1], s1[2]));
        bool b2 = mat_is_opaque(sub_at(ctx, s2[0], s2[1], s2[2]));
        bool bc = mat_is_opaque(sub_at(ctx, sc[0], sc[1], sc[2]));
        int level = (b1 && b2) ? 0 : 3 - (int)(b1 + b2 + bc);
        ao_out[vi] = k_ao_mult[level];
    }
}

static void face_corners(int face, int sx, int sy, int sz, float size, float p[4][3]) {
    float x0 = (float)sx, y0 = (float)sy, z0 = (float)sz;
    float x1 = x0 + size, y1 = y0 + size, z1 = z0 + size;
    switch (face) {
        case 0:
            p[0][0] = x1; p[0][1] = y0; p[0][2] = z1;
            p[1][0] = x1; p[1][1] = y0; p[1][2] = z0;
            p[2][0] = x1; p[2][1] = y1; p[2][2] = z0;
            p[3][0] = x1; p[3][1] = y1; p[3][2] = z1;
            break;
        case 1:
            p[0][0] = x0; p[0][1] = y0; p[0][2] = z0;
            p[1][0] = x0; p[1][1] = y0; p[1][2] = z1;
            p[2][0] = x0; p[2][1] = y1; p[2][2] = z1;
            p[3][0] = x0; p[3][1] = y1; p[3][2] = z0;
            break;
        case 2:
            p[0][0] = x0; p[0][1] = y1; p[0][2] = z1;
            p[1][0] = x1; p[1][1] = y1; p[1][2] = z1;
            p[2][0] = x1; p[2][1] = y1; p[2][2] = z0;
            p[3][0] = x0; p[3][1] = y1; p[3][2] = z0;
            break;
        case 3:
            p[0][0] = x0; p[0][1] = y0; p[0][2] = z0;
            p[1][0] = x1; p[1][1] = y0; p[1][2] = z0;
            p[2][0] = x1; p[2][1] = y0; p[2][2] = z1;
            p[3][0] = x0; p[3][1] = y0; p[3][2] = z1;
            break;
        case 4:
            p[0][0] = x0; p[0][1] = y0; p[0][2] = z1;
            p[1][0] = x1; p[1][1] = y0; p[1][2] = z1;
            p[2][0] = x1; p[2][1] = y1; p[2][2] = z1;
            p[3][0] = x0; p[3][1] = y1; p[3][2] = z1;
            break;
        default:
            p[0][0] = x1; p[1][0] = x0; p[2][0] = x0; p[3][0] = x1;
            p[0][1] = y0; p[1][1] = y0; p[2][1] = y1; p[3][1] = y1;
            p[0][2] = z0; p[1][2] = z0; p[2][2] = z0; p[3][2] = z0;
            break;
    }
}

void uv_rect(int tile, float u0, float v0, float u1, float v1, float uv[4][2]) {
    float ts = (float)ATLAS_TILE_PX;
    float ax = (float)(tile % ATLAS_TILES_PER_SIDE) * ts;
    float ay = (float)(tile / ATLAS_TILES_PER_SIDE) * ts;
    float W = (float)ATLAS_SIZE_PX;
    float e = 0.02f;
    float l = (ax + e) / W + u0 * (ts - 2.0f * e) / W;
    float r = (ax + e) / W + u1 * (ts - 2.0f * e) / W;
    float t = (ay + e) / W + v0 * (ts - 2.0f * e) / W;
    float btm = (ay + e) / W + v1 * (ts - 2.0f * e) / W;
    uv[0][0] = l; uv[0][1] = btm;
    uv[1][0] = r; uv[1][1] = btm;
    uv[2][0] = r; uv[2][1] = t;
    uv[3][0] = l; uv[3][1] = t;
}

static void quadrant_for_face(int face, int sx, int sy, int sz, float* u0, float* v0) {
    switch (face) {
        case 0: *u0 = (float)(1 - (sz & 1)) * 0.5f; *v0 = (float)(1 - (sy & 1)) * 0.5f; break;
        case 1: *u0 = (float)(sz & 1) * 0.5f;       *v0 = (float)(1 - (sy & 1)) * 0.5f; break;
        case 2: *u0 = (float)(sx & 1) * 0.5f;       *v0 = (float)(1 - (sz & 1)) * 0.5f; break;
        case 3: *u0 = (float)(sx & 1) * 0.5f;       *v0 = (float)(sz & 1) * 0.5f;       break;
        case 4: *u0 = (float)(sx & 1) * 0.5f;       *v0 = (float)(1 - (sy & 1)) * 0.5f; break;
        default:*u0 = (float)(1 - (sx & 1)) * 0.5f; *v0 = (float)(1 - (sy & 1)) * 0.5f; break;
    }
}

void build_chunk_mesh(WorldState* w, WorldChunk* c, ChunkMesh* out) {
    MeshCtx ctx = {w, c, c->cx * CHUNK_BX * SUB_PER_BIG, 0, c->cz * CHUNK_BZ * SUB_PER_BIG};
    mesh_buffer_reset(&out->opaque);
    mesh_buffer_reset(&out->cutout);
    mesh_buffer_reset(&out->water);

    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int by = 0; by < CHUNK_BY; by++)
            for (int bz = 0; bz < CHUNK_BZ; bz++) {
                VoxelBlock2x2x2* blk = &c->blocks[bx][by][bz];
                bool uniform = big_is_uniform(blk);
                if (uniform && blk->sub_materials[0] == MAT_AIR) continue;

                for (int face = 0; face < 6; face++) {
                    int dx = k_face_normal[face][0], dy = k_face_normal[face][1], dz = k_face_normal[face][2];
                    int nbx = bx + dx, nby = by + dy, nbz = bz + dz;
                    Material nb_mat = MAT_AIR;
                    bool nb_uniform = true;
                    if (nbx >= 0 && nby >= 0 && nbz >= 0 && nbx < CHUNK_BX && nby < CHUNK_BY && nbz < CHUNK_BZ) {
                        VoxelBlock2x2x2* nb = &c->blocks[nbx][nby][nbz];
                        nb_uniform = big_is_uniform(nb);
                        nb_mat = (Material)nb->sub_materials[0];
                    } else if (nby < 0) {
                        nb_mat = MAT_STONE;
                    } else if (nby >= CHUNK_BY) {
                        nb_mat = MAT_AIR;
                    } else {
                        int nx0 = bx * 2 + (dx > 0 ? 2 : (dx < 0 ? -1 : 0));
                        int ny0 = by * 2 + (dy > 0 ? 2 : (dy < 0 ? -1 : 0));
                        int nz0 = bz * 2 + (dz > 0 ? 2 : (dz < 0 ? -1 : 0));
                        nb_mat = sub_at(&ctx, nx0, ny0, nz0);
                        nb_uniform = true;
                        static const int nb_off[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {1, 0, 1},
                                                         {0, 1, 0}, {1, 1, 0}, {0, 1, 1}, {1, 1, 1}};
                        for (int s = 1; s < 8 && nb_uniform; s++)
                            if (sub_at(&ctx, nx0 + nb_off[s][0], ny0 + nb_off[s][1], nz0 + nb_off[s][2]) != nb_mat)
                                nb_uniform = false;
                    }

                    bool draw_big = uniform && nb_uniform;
                    if (draw_big) {
                        Material m = (Material)blk->sub_materials[0];
                        bool visible;
                        if (mat_is_opaque(m))
                            visible = !mat_is_opaque(nb_mat);
                        else if (mat_is_liquid(m))
                            visible = nb_mat == MAT_AIR;
                        else
                            visible = nb_mat != m && !mat_is_opaque(nb_mat);
                        if (!visible) continue;

                        uint8_t li = light_at(&ctx, bx * 2 + (dx > 0 ? 2 : 0) + (dx < 0 ? -1 : 0),
                                              by * 2 + (dy > 0 ? 2 : 0) + (dy < 0 ? -1 : 0),
                                              bz * 2 + (dz > 0 ? 2 : 0) + (dz < 0 ? -1 : 0));
                        float light_f = 0.35f + 0.65f * ((float)li / 15.0f);
                        float shade = k_face_shade[face] * light_f;
                        Material m2 = (Material)blk->sub_materials[0];
                        int tile = face == 2 ? g_blocks[m2].tile_top
                                  : face == 3 ? g_blocks[m2].tile_bottom
                                              : g_blocks[m2].tile_side;
                        float p[4][3], uv[4][2];
                        face_corners(face, bx * 2, by * 2, bz * 2, 2.0f, p);
                        float ao[4];
                        int ao_base[3] = {bx * 2, by * 2, bz * 2};
                        face_ao(&ctx, face, ao_base, 2, p, ao);
                        float ox = (float)(c->cx * CHUNK_BX * SUB_PER_BIG);
                        float oz = (float)(c->cz * CHUNK_BZ * SUB_PER_BIG);
                        for (int i = 0; i < 4; i++) {
                            p[i][0] += ox;
                            p[i][2] += oz;
                        }
                        if (mat_is_liquid(m2) && face == 2) {
                            for (int i = 0; i < 4; i++) p[i][1] -= 0.15f;
                        }
                        uv_rect(tile, 0, 0, 1, 1, uv);
                        float shades[4];
                        for (int i = 0; i < 4; i++) shades[i] = shade * ao[i];
                        MeshBuffer* dst = mat_is_liquid(m2) ? &out->water : (mat_is_cutout(m2) ? &out->cutout : &out->opaque);
                        emit_quad_shades(dst, p, uv, shades, face);
                        continue;
                    }

                    Material mats[8];
                    for (int i = 0; i < 8; i++) mats[i] = (Material)blk->sub_materials[i];
                    static const int s_off[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {1, 0, 1},
                                                    {0, 1, 0}, {1, 1, 0}, {0, 1, 1}, {1, 1, 1}};
                    for (int s = 0; s < 8; s++) {
                        Material m = mats[s];
                        if (m == MAT_AIR) continue;
                        int sx = bx * 2 + s_off[s][0];
                        int sy = by * 2 + s_off[s][1];
                        int sz = bz * 2 + s_off[s][2];
                        int ax = s_off[s][0] + dx, ay = s_off[s][1] + dy, az = s_off[s][2] + dz;
                        Material nsub;
                        if (ax >= 0 && ax < 2 && ay >= 0 && ay < 2 && az >= 0 && az < 2) {
                            nsub = mats[SUB_IDX(ax, ay, az)];
                        } else {
                            int nsx = sx + dx, nsy = sy + dy, nsz = sz + dz;
                            if (nsy < 0) nsub = MAT_STONE;
                            else if (nsy >= WORLD_SUB_Y) nsub = MAT_AIR;
                            else nsub = sub_at(&ctx, nsx, nsy, nsz);
                        }
                        bool visible;
                        if (mat_is_opaque(m))
                            visible = !mat_is_opaque(nsub);
                        else if (mat_is_liquid(m))
                            visible = nsub == MAT_AIR;
                        else
                            visible = nsub != m && !mat_is_opaque(nsub);
                        if (!visible) continue;

                        uint8_t li = light_at(&ctx, sx + dx, sy + dy, sz + dz);
                        float light_f = 0.35f + 0.65f * ((float)li / 15.0f);
                        float shade = k_face_shade[face] * light_f;
                        int tile = face == 2 ? g_blocks[m].tile_top
                                  : face == 3 ? g_blocks[m].tile_bottom
                                              : g_blocks[m].tile_side;
                        float p[4][3], uv[4][2];
                        face_corners(face, sx, sy, sz, 1.0f, p);
                        float ao[4];
                        int ao_base[3] = {sx, sy, sz};
                        face_ao(&ctx, face, ao_base, 1, p, ao);
                        float ox = (float)(c->cx * CHUNK_BX * SUB_PER_BIG);
                        float oz = (float)(c->cz * CHUNK_BZ * SUB_PER_BIG);
                        for (int i = 0; i < 4; i++) {
                            p[i][0] += ox;
                            p[i][2] += oz;
                        }
                        if (mat_is_liquid(m) && face == 2) {
                            for (int i = 0; i < 4; i++) p[i][1] -= 0.15f;
                        }
                        if (mat_is_cutout(m)) {
                            uv_rect(tile, 0, 0, 1, 1, uv);
                        } else {
                            float u0, v0;
                            quadrant_for_face(face, s_off[s][0], s_off[s][1], s_off[s][2], &u0, &v0);
                            uv_rect(tile, u0, v0, u0 + 0.5f, v0 + 0.5f, uv);
                        }
                        float shades[4];
                        for (int i = 0; i < 4; i++) shades[i] = shade * ao[i];
                        MeshBuffer* dst = mat_is_liquid(m) ? &out->water : (mat_is_cutout(m) ? &out->cutout : &out->opaque);
                        emit_quad_shades(dst, p, uv, shades, face);
                    }
                }
            }
}
