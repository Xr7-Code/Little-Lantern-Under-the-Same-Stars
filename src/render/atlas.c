#include "atlas.h"
#include "../core/noise.h"

#define ATLAS_SEED 0xBEEFCAFEu

typedef struct {
    uint8_t r, g, b, a;
} Px;

static Px* g_atlas;

static void set(int tile, int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= ATLAS_TILE_PX || y >= ATLAS_TILE_PX) return;
    int tx = (tile % ATLAS_TILES_PER_SIDE) * ATLAS_TILE_PX + x;
    int ty = (tile / ATLAS_TILES_PER_SIDE) * ATLAS_TILE_PX + y;
    Px* p = &g_atlas[ty * ATLAS_SIZE_PX + tx];
    p->r = r;
    p->g = g;
    p->b = b;
    p->a = a;
}

static int vary(int tile, int x, int y, int amp) {
    uint32_t h = noise_hash3(ATLAS_SEED ^ (uint32_t)tile * 31u, x, y, tile);
    return (int)(h % (uint32_t)(amp * 2 + 1)) - amp;
}

static void fill_flat(int tile, uint8_t r, uint8_t g, uint8_t b, int amp) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int v = vary(tile, x, y, amp);
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static void plank_fill(int tile, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int v = vary(tile, x, y, 10);
            bool seam = (y == 3 || y == 7) || (x == ((tile * 5 + (y / 4) * 3) % 8) && y % 4 < 3);
            if (seam) {
                v -= 28;
            }
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static void shingle_fill(int tile, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int v = vary(tile, x, y, 8);
            int row = y / 2;
            bool edge = (y % 2 == 1) || (x == ((row * 3 + tile) % 8)) || y == 7;
            if (edge) v -= 30;
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static void bark_fill(int tile, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            uint32_t h = noise_hash3(ATLAS_SEED ^ (uint32_t)tile * 17u, x, y / 2, tile);
            int v = (int)(h % 26) - 13;
            if (x % 3 == 0) v -= 14;
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static void leaves_fill(int tile, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            uint32_t h = noise_hash3(ATLAS_SEED ^ (uint32_t)tile * 23u, x, y, tile);
            if (h % 10 < 2) {
                set(tile, x, y, 0, 0, 0, 0);
                continue;
            }
            int v = (int)(h % 30) - 15;
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static void paint_log_top(int tile, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int dx = x - 3, dy = y - 3;
            int d = dx * dx + dy * dy;
            int v = (d % 3 == 0) ? -22 : ((d % 5 == 0) ? 12 : 0) + vary(tile, x, y, 6);
            if (d > 17) v -= 30;
            set(tile, x, y, (uint8_t)ll_clampi(r + v, 0, 255), (uint8_t)ll_clampi(g + v, 0, 255),
                (uint8_t)ll_clampi(b + v, 0, 255), 255);
        }
}

static const uint8_t k_font[58][5] = {
    [0] = {0, 0, 0, 0, 0},      [1] = {2, 2, 2, 0, 2},  [2] = {5, 5, 0, 0, 0},  [3] = {5, 7, 5, 7, 5},
    [4] = {3, 6, 2, 3, 6},      [5] = {5, 1, 2, 4, 5},  [6] = {6, 5, 6, 5, 3},  [7] = {2, 2, 0, 0, 0},
    [8] = {1, 2, 2, 2, 1},      [9] = {4, 2, 2, 2, 4},  [10] = {0, 5, 2, 5, 0}, [11] = {0, 2, 7, 2, 0},
    [12] = {0, 0, 0, 2, 4},     [13] = {0, 0, 7, 0, 0}, [14] = {0, 0, 0, 0, 2}, [15] = {1, 1, 2, 4, 4},
    [16] = {7, 5, 5, 5, 7},     [17] = {2, 6, 2, 2, 7}, [18] = {6, 1, 2, 4, 7}, [19] = {7, 1, 3, 1, 7},
    [20] = {5, 5, 7, 1, 1},     [21] = {7, 4, 6, 1, 6}, [22] = {3, 4, 7, 5, 7}, [23] = {7, 1, 2, 2, 2},
    [24] = {7, 5, 7, 5, 7},     [25] = {7, 5, 7, 1, 6}, [26] = {0, 2, 0, 2, 0}, [27] = {0, 2, 0, 2, 4},
    [28] = {1, 2, 4, 2, 1},     [29] = {0, 7, 0, 7, 0}, [30] = {4, 2, 1, 2, 4}, [31] = {6, 1, 2, 0, 2},
    [32] = {2, 5, 7, 5, 5},     [33] = {6, 5, 6, 5, 6}, [34] = {3, 4, 4, 4, 3}, [35] = {6, 5, 5, 5, 6},
    [36] = {7, 4, 6, 4, 7},     [37] = {7, 4, 6, 4, 4}, [38] = {3, 4, 5, 5, 3}, [39] = {5, 5, 7, 5, 5},
    [40] = {7, 2, 2, 2, 7},     [41] = {1, 1, 1, 5, 2}, [42] = {5, 5, 6, 5, 5}, [43] = {4, 4, 4, 4, 7},
    [44] = {5, 7, 7, 5, 5},     [45] = {6, 5, 5, 5, 5}, [46] = {2, 5, 5, 5, 2}, [47] = {6, 5, 6, 4, 4},
    [48] = {2, 5, 5, 6, 3},     [49] = {6, 5, 6, 5, 5}, [50] = {3, 4, 2, 1, 6}, [51] = {7, 2, 2, 2, 2},
    [52] = {5, 5, 5, 5, 7},     [53] = {5, 5, 5, 5, 2}, [54] = {5, 5, 7, 7, 5}, [55] = {5, 5, 2, 5, 5},
    [56] = {5, 5, 2, 2, 2},     [57] = {7, 1, 2, 4, 7},
};

int font_glyph_tile(char c) {
    if (c < ' ' || c > 'Z') return -1;
    return TILE_FONT_BASE + (c - ' ');
}

static void paint_font(void) {
    for (int i = 0; i < 64; i++)
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) set(TILE_FONT_BASE + i, x, y, 0, 0, 0, 0);
    for (int i = 0; i < (int)(sizeof(k_font) / sizeof(k_font[0])); i++) {
        for (int row = 0; row < 5; row++) {
            uint8_t bits = k_font[i][row];
            for (int col = 0; col < 3; col++) {
                if (bits & (1 << (2 - col))) set(TILE_FONT_BASE + i, col + 2, row + 1, 240, 240, 240, 255);
            }
        }
    }
}

static void paint_tile(int tile) {
    switch (tile) {
        case TILE_GRASS_TOP:
            fill_flat(tile, 92, 138, 62, 12);
            break;
        case TILE_GRASS_SIDE:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    uint32_t h = noise_hash3(ATLAS_SEED ^ 0xB1u, x, 0, 0);
                    int grass_rows = 2 + (int)(h % 2);
                    int v = vary(tile, x, y, 10);
                    if (y < grass_rows)
                        set(tile, x, y, (uint8_t)(92 + v), (uint8_t)(138 + v), (uint8_t)(62 + v), 255);
                    else
                        set(tile, x, y, (uint8_t)(121 + v), (uint8_t)(85 + v), (uint8_t)(58 + v), 255);
                }
            break;
        case TILE_DIRT:
            fill_flat(tile, 121, 85, 58, 12);
            break;
        case TILE_PATH:
            fill_flat(tile, 148, 122, 84, 10);
            break;
        case TILE_SAND:
            fill_flat(tile, 218, 205, 158, 8);
            break;
        case TILE_GRAVEL:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    uint32_t h = noise_hash3(ATLAS_SEED ^ 0xB6u, x / 2, y / 2, 5);
                    int v = (int)(h % 36) - 18 + vary(tile, x, y, 5);
                    set(tile, x, y, (uint8_t)(112 + v), (uint8_t)(106 + v), (uint8_t)(98 + v), 255);
                }
            break;
        case TILE_CLAY:
            fill_flat(tile, 148, 106, 78, 8);
            break;
        case TILE_STONE:
            fill_flat(tile, 130, 130, 134, 10);
            break;
        case TILE_DEEP_STONE:
            fill_flat(tile, 84, 84, 92, 9);
            break;
        case TILE_MOSS_STONE:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    uint32_t h = noise_hash3(ATLAS_SEED ^ 0xBAu, x, y, 3);
                    bool moss = (h % 9) < 4;
                    int v = vary(tile, x, y, 9);
                    if (moss)
                        set(tile, x, y, (uint8_t)(92 + v), (uint8_t)(126 + v), (uint8_t)(64 + v), 255);
                    else
                        set(tile, x, y, (uint8_t)(126 + v), (uint8_t)(126 + v), (uint8_t)(130 + v), 255);
                }
            break;
        case TILE_SNOW:
            fill_flat(tile, 240, 244, 250, 5);
            break;
        case TILE_ICE:
            fill_flat(tile, 172, 212, 234, 7);
            for (int i = 0; i < 5; i++) {
                int x = (int)(noise_hash3(ATLAS_SEED, i, 1, 9) % 8);
                for (int y = 0; y < 8; y++) set(tile, x, y, 200, 228, 244, 255);
            }
            break;
        case TILE_WATER:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    int wave = ((x + y * 2) % 8) < 3 ? 10 : -6;
                    int v = vary(tile, x, y, 4);
                    set(tile, x, y, (uint8_t)(48 + v), (uint8_t)(108 + wave + v), (uint8_t)(178 + wave / 2 + v), 255);
                }
            break;
        case TILE_OAK_PLANKS:
            plank_fill(tile, 168, 132, 80);
            break;
        case TILE_PINE_PLANKS:
            plank_fill(tile, 122, 90, 56);
            break;
        case TILE_BIRCH_PLANKS:
            plank_fill(tile, 212, 202, 168);
            break;
        case TILE_TIMBER:
            fill_flat(tile, 224, 216, 198, 6);
            for (int i = 0; i < 8; i++) {
                set(tile, i, i, 92, 68, 44, 255);
                if (i < 7) set(tile, i + 1, i, 92, 68, 44, 255);
            }
            for (int i = 0; i < 8; i++) {
                set(tile, 0, i, 92, 68, 44, 255);
                set(tile, 7, i, 92, 68, 44, 255);
            }
            break;
        case TILE_STONE_BRICK:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    bool mortar = (y % 4 == 0) || (x == ((y / 4) % 2 ? 2 : 6));
                    int v = vary(tile, x, y, 9);
                    if (mortar)
                        set(tile, x, y, (uint8_t)(96 + v), (uint8_t)(96 + v), (uint8_t)(100 + v), 255);
                    else
                        set(tile, x, y, (uint8_t)(138 + v), (uint8_t)(138 + v), (uint8_t)(142 + v), 255);
                }
            break;
        case TILE_CUT_STONE:
            fill_flat(tile, 140, 140, 146, 8);
            for (int i = 0; i < 8; i++) {
                set(tile, i, 0, 110, 110, 116, 255);
                set(tile, i, 7, 110, 110, 116, 255);
                set(tile, 0, i, 110, 110, 116, 255);
                set(tile, 7, i, 110, 110, 116, 255);
            }
            break;
        case TILE_BRICK:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    bool mortar = (y % 4 == 3) || (x == ((y / 4) % 2 ? 1 : 5) && y % 4 != 3);
                    int v = vary(tile, x, y, 8);
                    if (mortar)
                        set(tile, x, y, (uint8_t)(188 + v), (uint8_t)(182 + v), (uint8_t)(172 + v), 255);
                    else
                        set(tile, x, y, (uint8_t)(158 + v), (uint8_t)(86 + v), (uint8_t)(70 + v), 255);
                }
            break;
        case TILE_ROOF_WOOD:
            shingle_fill(tile, 124, 92, 58);
            break;
        case TILE_ROOF_SLATE:
            shingle_fill(tile, 92, 98, 110);
            break;
        case TILE_ROOF_TILE:
            shingle_fill(tile, 168, 92, 70);
            break;
        case TILE_GLASS:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    bool frame = x == 0 || y == 0 || x == 7 || y == 7;
                    if (frame)
                        set(tile, x, y, 214, 232, 240, 255);
                    else if ((x == y && x < 4) || (x == y - 1 && x >= 4))
                        set(tile, x, y, 235, 245, 250, 120);
                    else
                        set(tile, x, y, 190, 215, 228, 36);
                }
            break;
        case TILE_PANE_GLASS:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    bool frame = x == 3 || y == 3 || x == 7 || y == 7 || x == 0 || y == 0;
                    set(tile, x, y, frame ? 214 : 200, frame ? 232 : 222, frame ? 240 : 234, frame ? 255 : 30);
                }
            break;
        case TILE_CLOTH_RED:
            fill_flat(tile, 158, 62, 54, 9);
            break;
        case TILE_CLOTH_GREEN:
            fill_flat(tile, 84, 118, 76, 9);
            break;
        case TILE_CLOTH_BLUE:
            fill_flat(tile, 70, 92, 148, 9);
            break;
        case TILE_SLEEPSACK:
            fill_flat(tile, 196, 172, 108, 10);
            for (int x = 0; x < 8; x++) {
                set(tile, x, 1, 96, 78, 52, 255);
                set(tile, x, 6, 96, 78, 52, 255);
            }
            break;
        case TILE_WORKBENCH_TOP:
            plank_fill(tile, 168, 132, 80);
            for (int i = 0; i < 8; i++) {
                set(tile, i, 3, 110, 82, 48, 255);
                set(tile, 3, i, 110, 82, 48, 255);
            }
            break;
        case TILE_WORKBENCH_SIDE:
            plank_fill(tile, 148, 114, 68);
            for (int x = 2; x < 6; x++) set(tile, x, 2, 90, 90, 96, 255);
            break;
        case TILE_FURNACE_FRONT:
            fill_flat(tile, 118, 118, 122, 8);
            for (int y = 4; y < 7; y++)
                for (int x = 2; x < 6; x++)
                    set(tile, x, y, (uint8_t)(240 - y * 20), (uint8_t)(140 - y * 10), 40, 255);
            break;
        case TILE_FURNACE_SIDE:
            fill_flat(tile, 122, 122, 126, 8);
            break;
        case TILE_CHEST_SIDE:
            plank_fill(tile, 152, 108, 60);
            for (int x = 0; x < 8; x++) set(tile, x, 3, 120, 120, 126, 255);
            set(tile, 3, 3, 190, 190, 196, 255);
            set(tile, 4, 3, 190, 190, 196, 255);
            break;
        case TILE_CHEST_TOP:
            plank_fill(tile, 160, 116, 66);
            break;
        case TILE_DOOR:
            plank_fill(tile, 140, 102, 60);
            for (int y = 0; y < 8; y++) set(tile, 6, y, 96, 70, 42, 255);
            set(tile, 2, 4, 210, 190, 120, 255);
            break;
        case TILE_TORCH:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) set(tile, x, y, 0, 0, 0, 0);
            for (int y = 3; y < 8; y++) {
                set(tile, 3, y, 110, 82, 48, 255);
                set(tile, 4, y, 96, 70, 42, 255);
            }
            set(tile, 3, 2, 255, 216, 110, 255);
            set(tile, 4, 2, 255, 216, 110, 255);
            set(tile, 3, 1, 255, 176, 64, 255);
            set(tile, 4, 1, 255, 240, 180, 255);
            set(tile, 4, 0, 255, 240, 180, 255);
            break;
        case TILE_LANTERN:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    bool frame = x < 2 || x > 5 || y < 1 || y > 6;
                    set(tile, x, y, frame ? 58 : 255, frame ? 54 : 214, frame ? 50 : 130, 255);
                }
            break;
        case TILE_EMBER:
            fill_flat(tile, 96, 44, 30, 12);
            for (int i = 0; i < 6; i++) {
                int x = (int)(noise_hash3(ATLAS_SEED ^ 0xE7u, i, 3, 1) % 8);
                int y = (int)(noise_hash3(ATLAS_SEED ^ 0xE7u, i, 5, 2) % 8);
                set(tile, x, y, 255, 150, 50, 255);
            }
            break;
        case TILE_LOG_OAK_SIDE:
            bark_fill(tile, 110, 82, 50);
            break;
        case TILE_LOG_OAK_TOP:
            paint_log_top(tile, 176, 140, 88);
            break;
        case TILE_LOG_PINE_SIDE:
            bark_fill(tile, 82, 62, 42);
            break;
        case TILE_LOG_PINE_TOP:
            paint_log_top(tile, 150, 118, 74);
            break;
        case TILE_LOG_BIRCH_SIDE:
            fill_flat(tile, 226, 222, 208, 6);
            for (int i = 0; i < 4; i++) {
                int y = (int)(noise_hash3(ATLAS_SEED ^ 0xB1Cu, i, 7, 3) % 8);
                int x0 = (int)(noise_hash3(ATLAS_SEED ^ 0xB1Cu, i, 2, 4) % 5);
                for (int x = x0; x < x0 + 3 && x < 8; x++) set(tile, x, y, 60, 58, 54, 255);
            }
            break;
        case TILE_LOG_BIRCH_TOP:
            paint_log_top(tile, 214, 206, 182);
            break;
        case TILE_LEAVES_OAK:
            leaves_fill(tile, 74, 122, 54);
            break;
        case TILE_LEAVES_PINE:
            leaves_fill(tile, 52, 94, 62);
            break;
        case TILE_LEAVES_BIRCH:
            leaves_fill(tile, 108, 142, 70);
            break;
        case TILE_LEAVES_APPLE:
            leaves_fill(tile, 78, 126, 56);
            set(tile, 2, 2, 214, 62, 48, 255);
            set(tile, 2, 3, 214, 62, 48, 255);
            set(tile, 5, 5, 226, 74, 52, 255);
            set(tile, 6, 5, 226, 74, 52, 255);
            break;
        case TILE_TALL_GRASS:
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) set(tile, x, y, 0, 0, 0, 0);
            for (int x = 0; x < 8; x++) {
                uint32_t bh = noise_hash3(ATLAS_SEED ^ 0x67A5u, x, 0, tile);
                int top = 1 + (int)(bh % 5);
                int lean = (int)(bh % 3) - 1;
                for (int y = 7; y >= top; y--) {
                    int xx = x + (y < 4 ? lean : 0);
                    if (xx < 0 || xx > 7) continue;
                    int v = vary(tile, xx, y, 14);
                    set(tile, xx, y, (uint8_t)ll_clampi(84 + v, 0, 255), (uint8_t)ll_clampi(134 + v, 0, 255),
                        (uint8_t)ll_clampi(58 + v, 0, 255), 255);
                }
            }
            break;
        case TILE_FLOWER_RED:
        case TILE_FLOWER_WHITE: {
            bool red = tile == TILE_FLOWER_RED;
            uint8_t pr = red ? 214 : 246, pg = red ? 64 : 244, pb = red ? 48 : 238;
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) set(tile, x, y, 0, 0, 0, 0);
            for (int y = 3; y < 8; y++) set(tile, 3, y, 74, 118, 52, 255);
            set(tile, 2, 5, 88, 130, 58, 255);
            set(tile, 4, 4, 88, 130, 58, 255);
            set(tile, 3, 0, pr, pg, pb, 255);
            set(tile, 2, 1, pr, pg, pb, 255);
            set(tile, 3, 1, 250, 208, 88, 255);
            set(tile, 4, 1, pr, pg, pb, 255);
            set(tile, 2, 2, pr, pg, pb, 255);
            set(tile, 3, 2, pr, pg, pb, 255);
            set(tile, 4, 2, pr, pg, pb, 255);
            break;
        }
        case TILE_WHITE:
            fill_flat(tile, 255, 255, 255, 0);
            break;
        case TILE_FOX_ORANGE:
            fill_flat(tile, 208, 122, 52, 8);
            break;
        case TILE_FOX_CREAM:
            fill_flat(tile, 236, 224, 202, 6);
            break;
        case TILE_FOX_DARK:
            fill_flat(tile, 72, 52, 40, 6);
            break;
        case TILE_GUARDIAN_WOOD:
            fill_flat(tile, 112, 86, 60, 10);
            break;
        case TILE_GUARDIAN_MOSS:
            fill_flat(tile, 92, 122, 70, 10);
            break;
        case TILE_GUARDIAN_BONE:
            fill_flat(tile, 226, 220, 204, 6);
            break;
        case TILE_GUARDIAN_GLOW:
            fill_flat(tile, 255, 240, 170, 0);
            break;
        default:
            if (tile >= TILE_FONT_BASE && tile < TILE_FONT_BASE + 64) break;
            fill_flat(tile, 255, 0, 255, 0);
            break;
    }
}

uint32_t* atlas_generate(void) {
    g_atlas = calloc(ATLAS_SIZE_PX * ATLAS_SIZE_PX, sizeof(uint32_t));
    if (!g_atlas) return NULL;
    paint_font();
    for (int t = 0; t < TILE_ATLAS_COUNT; t++) paint_tile(t);
    uint32_t* out = (uint32_t*)g_atlas;
    g_atlas = NULL;
    return out;
}
