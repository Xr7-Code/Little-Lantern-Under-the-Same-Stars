#include "trees.h"
#include "terrain.h"
#include "../core/noise.h"

#define TREE_CELL 8
#define TREE_MARGIN 3

bool tree_candidate_in_cell(WorldState* w, int cell_x, int cell_z, int* out_bx, int* out_bz, int* out_species) {
    uint32_t h = noise_hash2(w->seed ^ 0x7EE51u, cell_x, cell_z);
    int off_x = (int)(h % TREE_CELL);
    int off_z = (int)(noise_hash2(w->seed ^ 0x3D7Au, cell_x, cell_z) % TREE_CELL);
    int root_bx = cell_x * TREE_CELL + off_x;
    int root_bz = cell_z * TREE_CELL + off_z;

    ColumnInfo ci;
    terrain_column(w, root_bx, root_bz, &ci);
    if (ci.height <= TERRAIN_SEA_BIG + 1) return false;

    ColumnInfo nb;
    int slope = 0;
    terrain_column(w, root_bx + 1, root_bz, &nb);
    slope += abs(nb.height - ci.height);
    terrain_column(w, root_bx - 1, root_bz, &nb);
    slope += abs(nb.height - ci.height);
    terrain_column(w, root_bx, root_bz + 1, &nb);
    slope += abs(nb.height - ci.height);
    terrain_column(w, root_bx, root_bz - 1, &nb);
    slope += abs(nb.height - ci.height);
    if (slope > 5) return false;

    int species;
    switch (ci.biome) {
        case BIOME_SNOW:
        case BIOME_FOREST_PINE:
            species = TREE_PINE;
            break;
        case BIOME_FOREST_OAK:
            species = (h % 7 == 3) ? TREE_BIRCH : TREE_OAK;
            break;
        case BIOME_MEADOW:
            if (h % 29 == 5) species = TREE_APPLE;
            else if (h % 3 == 0) species = TREE_OAK;
            else if (h % 3 == 1) species = TREE_BIRCH;
            else return false;
            break;
        case BIOME_MOUNTAIN:
            if (h % 9 != 0) return false;
            species = TREE_PINE;
            break;
        default:
            return false;
    }
    *out_bx = root_bx;
    *out_bz = root_bz;
    *out_species = species;
    return true;
}

static void shape_add(TreeShape* s, int dx, int dy, int dz, uint8_t mat) {
    if (s->count >= (int)(sizeof(s->cells) / sizeof(s->cells[0]))) return;
    s->cells[s->count].dx = (int8_t)dx;
    s->cells[s->count].dy = (int8_t)dy;
    s->cells[s->count].dz = (int8_t)dz;
    s->cells[s->count].mat = mat;
    s->count++;
}

void tree_build(WorldState* w, int root_bx, int root_bz, int species, TreeShape* shape) {
    uint32_t v = noise_hash2(w->seed ^ 0x1EE7u, root_bx, root_bz);
    shape->count = 0;
    Material leaf = MAT_LEAVES_OAK, log = MAT_LOG_OAK;
    int trunk_h = 4 + (int)(v % 3);
    if (species == TREE_PINE) {
        leaf = MAT_LEAVES_PINE;
        log = MAT_LOG_PINE;
        trunk_h = 6 + (int)(v % 4);
    } else if (species == TREE_BIRCH) {
        leaf = MAT_LEAVES_BIRCH;
        log = MAT_LOG_BIRCH;
        trunk_h = 4 + (int)(v % 2);
    } else if (species == TREE_APPLE) {
        leaf = MAT_LEAVES_APPLE;
        trunk_h = 3 + (int)(v % 2);
    }

    for (int dy = 0; dy < trunk_h; dy++) shape_add(shape, 0, dy, 0, (uint8_t)log);

    if (species == TREE_PINE) {
        int top = trunk_h + 1;
        for (int dy = trunk_h - 4; dy <= top; dy++) {
            int from_top = top - dy;
            int r = from_top == 0 ? 0 : (from_top <= 2 ? 1 : 2);
            for (int dx = -r; dx <= r; dx++)
                for (int dz = -r; dz <= r; dz++) {
                    if (dx == 0 && dz == 0 && dy <= trunk_h) continue;
                    if (abs(dx) + abs(dz) > r + 1) continue;
                    if (abs(dx) == r && abs(dz) == r && r > 1) continue;
                    shape_add(shape, dx, dy, dz, (uint8_t)leaf);
                }
        }
        shape_add(shape, 0, top + 1, 0, (uint8_t)leaf);
    } else {
        int crown_r = species == TREE_BIRCH ? 2 : 2 + (int)(v % 2);
        int crown_base = trunk_h - 2;
        for (int dy = 0; dy <= crown_r + 1; dy++) {
            int r = crown_r;
            if (dy >= crown_r) r = crown_r - (dy - crown_r);
            if (dy == 0) r = crown_r - 1;
            for (int dx = -r; dx <= r; dx++)
                for (int dz = -r; dz <= r; dz++) {
                    if (dx == 0 && dz == 0 && dy + crown_base < trunk_h) continue;
                    if (dx * dx + dz * dz > r * r + r) continue;
                    if (noise_hash3(w->seed ^ 0x9A11u, root_bx + dx, crown_base + dy, root_bz + dz) % 13 == 0)
                        continue;
                    shape_add(shape, dx, crown_base + dy, dz, (uint8_t)leaf);
                }
        }
        shape_add(shape, 0, trunk_h + 1, 0, (uint8_t)leaf);
    }
}

void trees_decorate(WorldState* w, WorldChunk* c) {
    int base_bx = c->cx * CHUNK_BX, base_bz = c->cz * CHUNK_BZ;
    int min_cell_x = (base_bx - TREE_MARGIN * TREE_CELL) >> 3;
    int max_cell_x = (base_bx + CHUNK_BX + TREE_MARGIN * TREE_CELL) >> 3;
    int min_cell_z = (base_bz - TREE_MARGIN * TREE_CELL) >> 3;
    int max_cell_z = (base_bz + CHUNK_BZ + TREE_MARGIN * TREE_CELL) >> 3;

    for (int cell_x = min_cell_x; cell_x <= max_cell_x; cell_x++)
        for (int cell_z = min_cell_z; cell_z <= max_cell_z; cell_z++) {
            int root_bx, root_bz, species;
            if (!tree_candidate_in_cell(w, cell_x, cell_z, &root_bx, &root_bz, &species)) continue;
            ColumnInfo ci;
            terrain_column(w, root_bx, root_bz, &ci);
            TreeShape shape;
            tree_build(w, root_bx, root_bz, species, &shape);
            for (int i = 0; i < shape.count; i++) {
                int wbx = root_bx + shape.cells[i].dx;
                int wby = ci.height + 1 + shape.cells[i].dy;
                int wbz = root_bz + shape.cells[i].dz;
                int lx = wbx - base_bx, lz = wbz - base_bz;
                if (lx < 0 || lz < 0 || lx >= CHUNK_BX || lz >= CHUNK_BZ) continue;
                if (wby <= 0 || wby >= CHUNK_BY) continue;
                VoxelBlock2x2x2* b = &c->blocks[lx][wby][lz];
                if (b->sub_materials[0] != MAT_AIR && shape.cells[i].mat != (uint8_t)MAT_LOG_OAK &&
                    shape.cells[i].mat != (uint8_t)MAT_LOG_PINE && shape.cells[i].mat != (uint8_t)MAT_LOG_BIRCH)
                    continue;
                for (int s = 0; s < 8; s++) b->sub_materials[s] = shape.cells[i].mat;
            }
        }
}

void vegetation_decorate(WorldState* w, WorldChunk* c, const ColumnInfo cols[CHUNK_BX][CHUNK_BZ]) {
    int base_bx = c->cx * CHUNK_BX, base_bz = c->cz * CHUNK_BZ;
    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int bz = 0; bz < CHUNK_BZ; bz++) {
            const ColumnInfo* ci = &cols[bx][bz];
            if (ci->height <= TERRAIN_SEA_BIG + 1 || ci->height + 1 >= CHUNK_BY) continue;
            if (ci->slope >= 2.0f) continue;
            int wbx = base_bx + bx, wbz = base_bz + bz;
            uint32_t h = noise_hash2(w->seed ^ 0x7E67u, wbx, wbz);
            VoxelBlock2x2x2* b = &c->blocks[bx][ci->height + 1][bz];
            if (b->sub_materials[0] != MAT_AIR) continue;

            Material plant = MAT_AIR;
            bool bush = false;
            switch (ci->biome) {
                case BIOME_MEADOW:
                    if (h % 4 == 0) plant = MAT_TALL_GRASS;
                    else if (h % 31 == 7) plant = MAT_FLOWER_RED;
                    else if (h % 37 == 11) plant = MAT_FLOWER_WHITE;
                    else if (h % 53 == 9) {
                        plant = MAT_LEAVES_APPLE;
                        bush = true;
                    }
                    break;
                case BIOME_FOREST_OAK:
                    if (h % 5 == 0) plant = MAT_TALL_GRASS;
                    else if (h % 23 == 3) plant = (h % 2) ? MAT_FLOWER_WHITE : MAT_FLOWER_RED;
                    else if (h % 19 == 7) {
                        plant = MAT_LEAVES_OAK;
                        bush = true;
                    }
                    break;
                case BIOME_FOREST_PINE:
                    if (h % 7 == 0) plant = MAT_TALL_GRASS;
                    else if (h % 29 == 11) {
                        plant = MAT_LEAVES_PINE;
                        bush = true;
                    }
                    break;
                default:
                    break;
            }
            if (plant == MAT_AIR) continue;

            if (bush) {
                for (int s = 0; s < 4; s++) b->sub_materials[s] = (uint8_t)plant;
            } else {
                int sx = (int)(h % 2);
                int sz = (int)((h >> 3) % 2);
                b->sub_materials[SUB_IDX(sx, 0, sz)] = (uint8_t)plant;
                b->sub_materials[SUB_IDX(sx, 1, sz)] = (uint8_t)plant;
            }
        }
}
