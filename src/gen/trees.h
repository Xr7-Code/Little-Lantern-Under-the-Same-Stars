#ifndef LL_TREES_H
#define LL_TREES_H

#include "../world/world.h"
#include "terrain.h"

typedef struct {
    int8_t dx, dy, dz;
    uint8_t mat;
} TreeCell;

typedef struct {
    TreeCell cells[320];
    int count;
} TreeShape;

bool tree_candidate_in_cell(WorldState* w, int cell_x, int cell_z, int* out_bx, int* out_bz, int* out_species);
void tree_build(WorldState* w, int root_bx, int root_bz, int species, TreeShape* shape);
void trees_decorate(WorldState* w, WorldChunk* c);
void vegetation_decorate(WorldState* w, WorldChunk* c, const ColumnInfo cols[CHUNK_BX][CHUNK_BZ]);

#define TREE_OAK 0
#define TREE_PINE 1
#define TREE_BIRCH 2
#define TREE_APPLE 3

#endif
