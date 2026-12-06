#ifndef LL_ATLAS_H
#define LL_ATLAS_H

#include "../core/util.h"
#include "../world/blocks.h"

#define ATLAS_TILES_PER_SIDE 16
#define ATLAS_TILE_PX 8
#define ATLAS_SIZE_PX (ATLAS_TILES_PER_SIDE * ATLAS_TILE_PX)
#define TILE_FONT_BASE 64

uint32_t* atlas_generate(void);
int font_glyph_tile(char c);

#endif
