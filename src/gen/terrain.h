#ifndef LL_TERRAIN_H
#define LL_TERRAIN_H

#include "../world/world.h"

typedef enum {
    BIOME_MEADOW = 0,
    BIOME_FOREST_OAK,
    BIOME_FOREST_PINE,
    BIOME_SNOW,
    BIOME_MOUNTAIN,
    BIOME_BEACH
} Biome;

typedef struct {
    int height;
    int snowline;
    Biome biome;
    float temp;
    float moist;
    float slope;
    bool river;
} ColumnInfo;

#define TERRAIN_SEA_BIG (SEA_LEVEL / SUB_PER_BIG)
#define TERRAIN_SEED_H 0xA53F9D1Bu
#define TERRAIN_SEED_MOUNTAIN 0x5F356495u
#define TERRAIN_SEED_MASK 0x91E10C77u
#define TERRAIN_SEED_VALLEY 0x33772B55u
#define TERRAIN_SEED_RIVER 0x77B0F3A2u
#define TERRAIN_SEED_TEMP 0x11C3A9F1u
#define TERRAIN_SEED_MOIST 0x22D4B8E3u
#define TERRAIN_SEED_PATCH 0x44A5C7D9u

void terrain_column(WorldState* w, int bx, int bz, ColumnInfo* out);
void terrain_generate_chunk(WorldState* w, WorldChunk* c);

#endif
