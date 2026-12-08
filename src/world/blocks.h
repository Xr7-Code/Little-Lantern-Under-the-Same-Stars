#ifndef LL_BLOCKS_H
#define LL_BLOCKS_H

#include "../core/util.h"

typedef enum {
    TILE_GRASS_TOP = 0,
    TILE_GRASS_SIDE,
    TILE_DIRT,
    TILE_PATH,
    TILE_SAND,
    TILE_GRAVEL,
    TILE_CLAY,
    TILE_STONE,
    TILE_DEEP_STONE,
    TILE_MOSS_STONE,
    TILE_SNOW,
    TILE_ICE,
    TILE_WATER,
    TILE_OAK_PLANKS,
    TILE_PINE_PLANKS,
    TILE_BIRCH_PLANKS,
    TILE_TIMBER,
    TILE_STONE_BRICK,
    TILE_CUT_STONE,
    TILE_BRICK,
    TILE_ROOF_WOOD,
    TILE_ROOF_SLATE,
    TILE_ROOF_TILE,
    TILE_GLASS,
    TILE_PANE_GLASS,
    TILE_CLOTH_RED,
    TILE_CLOTH_GREEN,
    TILE_CLOTH_BLUE,
    TILE_SLEEPSACK,
    TILE_WORKBENCH_TOP,
    TILE_WORKBENCH_SIDE,
    TILE_FURNACE_FRONT,
    TILE_FURNACE_SIDE,
    TILE_CHEST_SIDE,
    TILE_CHEST_TOP,
    TILE_DOOR,
    TILE_TORCH,
    TILE_LANTERN,
    TILE_EMBER,
    TILE_LOG_OAK_SIDE,
    TILE_LOG_OAK_TOP,
    TILE_LOG_PINE_SIDE,
    TILE_LOG_PINE_TOP,
    TILE_LOG_BIRCH_SIDE,
    TILE_LOG_BIRCH_TOP,
    TILE_LEAVES_OAK,
    TILE_LEAVES_PINE,
    TILE_LEAVES_BIRCH,
    TILE_LEAVES_APPLE,
    TILE_TALL_GRASS,
    TILE_FLOWER_RED,
    TILE_FLOWER_WHITE,
    TILE_WHITE,
    TILE_FOX_ORANGE,
    TILE_FOX_CREAM,
    TILE_FOX_DARK,
    TILE_GUARDIAN_WOOD,
    TILE_GUARDIAN_MOSS,
    TILE_GUARDIAN_BONE,
    TILE_GUARDIAN_GLOW,
    TILE_ATLAS_COUNT
} TileId;

#define MAT_FLAG_OPAQUE (1u << 0)
#define MAT_FLAG_SOLID (1u << 1)
#define MAT_FLAG_CUTOUT (1u << 2)
#define MAT_FLAG_LIQUID (1u << 3)
#define MAT_FLAG_GLOW (1u << 4)

typedef enum {
    MAT_AIR = 0,
    MAT_GRASS,
    MAT_DIRT,
    MAT_PATH,
    MAT_SAND,
    MAT_GRAVEL,
    MAT_CLAY,
    MAT_STONE,
    MAT_DEEP_STONE,
    MAT_MOSS_STONE,
    MAT_SNOW,
    MAT_ICE,
    MAT_WATER,
    MAT_OAK_PLANKS,
    MAT_PINE_PLANKS,
    MAT_BIRCH_PLANKS,
    MAT_TIMBER,
    MAT_STONE_BRICK,
    MAT_CUT_STONE,
    MAT_BRICK,
    MAT_ROOF_WOOD,
    MAT_ROOF_SLATE,
    MAT_ROOF_TILE,
    MAT_GLASS,
    MAT_PANE_GLASS,
    MAT_CLOTH_RED,
    MAT_CLOTH_GREEN,
    MAT_CLOTH_BLUE,
    MAT_SLEEPSACK,
    MAT_WORKBENCH,
    MAT_FURNACE,
    MAT_CHEST,
    MAT_DOOR,
    MAT_TORCH,
    MAT_LANTERN,
    MAT_EMBER,
    MAT_LOG_OAK,
    MAT_LOG_PINE,
    MAT_LOG_BIRCH,
    MAT_LEAVES_OAK,
    MAT_LEAVES_PINE,
    MAT_LEAVES_BIRCH,
    MAT_LEAVES_APPLE,
    MAT_TALL_GRASS,
    MAT_FLOWER_RED,
    MAT_FLOWER_WHITE,
    MAT_COUNT
} Material;

typedef struct {
    const char* name;
    uint8_t tile_top, tile_side, tile_bottom;
    uint8_t flags;
    uint8_t light_emit;
} BlockDef;

extern BlockDef g_blocks[MAT_COUNT];

void blocks_init(void);
static inline bool mat_is_opaque(Material m) {
    return m != MAT_AIR && (g_blocks[m].flags & MAT_FLAG_OPAQUE) != 0;
}
static inline bool mat_is_solid(Material m) {
    return m != MAT_AIR && (g_blocks[m].flags & MAT_FLAG_SOLID) != 0;
}
static inline bool mat_is_cutout(Material m) {
    return m != MAT_AIR && (g_blocks[m].flags & MAT_FLAG_CUTOUT) != 0;
}
static inline bool mat_is_liquid(Material m) {
    return m != MAT_AIR && (g_blocks[m].flags & MAT_FLAG_LIQUID) != 0;
}
static inline bool mat_is_transparent_to_light(Material m) {
    return m == MAT_AIR || mat_is_cutout(m) || mat_is_liquid(m) || m == MAT_GLASS || m == MAT_PANE_GLASS;
}

#endif
