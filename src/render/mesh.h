#ifndef LL_MESH_H
#define LL_MESH_H

#include "../world/world.h"

typedef struct {
    float* vertices;
    uint32_t* indices;
    int vertex_count;
    int index_count;
    int cap_vertices;
    int cap_indices;
} MeshBuffer;

typedef struct {
    MeshBuffer opaque;
    MeshBuffer cutout;
    MeshBuffer water;
} ChunkMesh;

void mesh_buffer_init(MeshBuffer* b);
void mesh_buffer_free(MeshBuffer* b);
void mesh_buffer_reset(MeshBuffer* b);

void build_chunk_mesh(WorldState* w, WorldChunk* c, ChunkMesh* out);
void emit_quad_shades(MeshBuffer* b, const float p[4][3], const float uv[4][2], const float shade[4], int face);
void emit_quad(MeshBuffer* b, const float p[4][3], const float uv[4][2], float shade, int face);
void uv_rect(int tile, float u0, float v0, float u1, float v1, float uv[4][2]);

#endif
