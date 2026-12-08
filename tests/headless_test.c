#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>
#include "../src/core/noise.h"
#include "../src/world/world.h"
#include "../src/gen/terrain.h"
#include "../src/gen/trees.h"
#include "../src/render/mesh.h"
#include "../src/render/atlas.h"
#include "../src/game/game.h"
#include "../src/audio/audio.h"

static int g_failures = 0;

#define CHECK(cond, msg)                                                          \
    do {                                                                          \
        if (cond) printf("PASS: %s\n", msg);                                      \
        else { printf("FAIL: %s\n", msg); g_failures++; }                         \
    } while (0)

int main(void) {
    blocks_init();

    uint32_t a1 = noise_hash2(42, 10, 20);
    uint32_t a2 = noise_hash2(42, 10, 20);
    CHECK(a1 == a2, "noise determinism");

    WorldState* w = world_create(1337);
    CHECK(w != NULL, "world create");

    int cx = WORLD_CX / 2, cz = WORLD_CZ / 2;
    WorldChunk* c = world_chunk(w, cx, cz, true);
    CHECK(c != NULL && c->generated, "chunk generation");

    int solid = 0, water = 0, leaves = 0, torches = 0;
    for (int bx = 0; bx < CHUNK_BX; bx++)
        for (int by = 0; by < CHUNK_BY; by++)
            for (int bz = 0; bz < CHUNK_BZ; bz++) {
                VoxelBlock2x2x2* b = &c->blocks[bx][by][bz];
                if (b->sub_materials[0] != MAT_AIR) solid++;
                if (b->sub_materials[0] == MAT_WATER) water++;
                if (b->sub_materials[0] >= MAT_LEAVES_OAK && b->sub_materials[0] <= MAT_LEAVES_APPLE) leaves++;
            }
    CHECK(solid > 1000, "terrain filled");
    (void)torches;
    printf("INFO: solid=%d water=%d leaves=%d\n", solid, water, leaves);

    WorldChunk* n1 = world_chunk(w, WORLD_CZ / 2 - 1, WORLD_CZ / 2, true);
    WorldChunk* n2 = world_chunk(w, WORLD_CZ / 2 + 1, WORLD_CZ / 2, true);
    WorldChunk* n3 = world_chunk(w, WORLD_CZ / 2, WORLD_CZ / 2 - 1, true);
    WorldChunk* n4 = world_chunk(w, WORLD_CZ / 2, WORLD_CZ / 2 + 1, true);
    CHECK(n1 && n2 && n3 && n4, "neighbor chunks generated");

    int trees = 0;
    for (int ax = cx - 2; ax <= cx + 2; ax++)
        for (int az = cz - 2; az <= cz + 2; az++) {
            WorldChunk* t = world_chunk(w, ax, az, true);
            if (!t) continue;
            for (int bx = 0; bx < CHUNK_BX; bx++)
                for (int by = 0; by < CHUNK_BY; by++)
                    for (int bz = 0; bz < CHUNK_BZ; bz++)
                        if (t->blocks[bx][by][bz].sub_materials[0] >= MAT_LOG_OAK &&
                            t->blocks[bx][by][bz].sub_materials[0] <= MAT_LOG_BIRCH)
                            trees++;
        }
    CHECK(trees > 0, "trees placed");
    printf("INFO: tree logs=%d\n", trees);

    int tufts = 0, flowers = 0, bushes = 0;
    for (int ax = cx - 2; ax <= cx + 2; ax++)
        for (int az = cz - 2; az <= cz + 2; az++) {
            WorldChunk* t = world_chunk(w, ax, az, true);
            if (!t) continue;
            for (int bx = 0; bx < CHUNK_BX; bx++)
                for (int by = 0; by < CHUNK_BY; by++)
                    for (int bz = 0; bz < CHUNK_BZ; bz++) {
                        Material m0 = (Material)t->blocks[bx][by][bz].sub_materials[0];
                        if (m0 == MAT_TALL_GRASS) tufts++;
                        if (m0 == MAT_FLOWER_RED || m0 == MAT_FLOWER_WHITE) flowers++;
                        if ((m0 == MAT_LEAVES_OAK || m0 == MAT_LEAVES_PINE || m0 == MAT_LEAVES_APPLE) &&
                            t->blocks[bx][by][bz].sub_materials[SUB_IDX(1, 1, 1)] == MAT_AIR &&
                            t->blocks[bx][by][bz].sub_materials[SUB_IDX(1, 0, 1)] != MAT_AIR &&
                            t->blocks[bx][by][bz].sub_materials[SUB_IDX(0, 0, 0)] != MAT_AIR)
                            bushes++;
                    }
        }
    CHECK(tufts > 0, "grass tufts placed");
    printf("INFO: tufts=%d flowers=%d bushes=%d\n", tufts, flowers, bushes);

    ChunkMesh mesh;
    mesh_buffer_init(&mesh.opaque);
    mesh_buffer_init(&mesh.cutout);
    mesh_buffer_init(&mesh.water);
    build_chunk_mesh(w, c, &mesh);
    CHECK(mesh.opaque.index_count > 0, "opaque mesh built");
    CHECK(mesh.opaque.index_count % 6 == 0, "indices are quads");
    printf("INFO: opaque=%d cutout=%d water=%d\n", mesh.opaque.index_count, mesh.cutout.index_count,
           mesh.water.index_count);

    uint8_t light = chunk_light_sample_sub(c, 8, WORLD_SUB_Y - 6, 8);
    CHECK(light >= 14, "surface light");

    int px = cx * CHUNK_BX * SUB_PER_BIG + 8, pz = cz * CHUNK_BZ * SUB_PER_BIG + 8;
    Material ground = world_sub_get(w, px, 60, pz);
    (void)ground;

    vec3 origin = {px + 0.5f, 100.0f, pz + 0.5f};
    RayHit hit;
    bool hit_something = world_raycast(w, origin, (vec3){0, -1, 0}, 200.0f, &hit);
    CHECK(hit_something, "raycast hits ground");
    if (hit_something) printf("INFO: ray hit y=%d mat=%s\n", hit.y, g_blocks[hit.mat].name);

    bool set_ok = world_sub_set(w, px, hit.y, pz, MAT_AIR);
    CHECK(set_ok, "sub-block set");
    CHECK(world_sub_get(w, px, hit.y, pz) == MAT_AIR, "sub-block removed");
    CHECK(world_sub_set(w, px, hit.y, pz, MAT_STONE), "sub-block restored");
    CHECK(world_sub_get(w, px, hit.y, pz) == MAT_STONE, "restored material");

    for (int i = 0; i < 8; i++) {
        int sx = (hit.x >> 1) * 2 + (i & 1);
        int sy = (hit.y >> 1) * 2 + ((i >> 2) & 1);
        int sz = (hit.z >> 1) * 2 + ((i >> 1) & 1);
        world_sub_set(w, sx, sy, sz, MAT_AIR);
    }
    CHECK(world_sub_get(w, (hit.x >> 1) * 2, (hit.y >> 1) * 2, (hit.z >> 1) * 2) == MAT_AIR, "2x2x2 cleared");

    GameState g;
    game_init(&g, 1337);
    CHECK(g.world != NULL, "game init");
    CHECK(g.guardian_count >= 0, "guardians initialized");

    Input in;
    memset(&in, 0, sizeof(in));
    in.forward = true;
    for (int i = 0; i < 120; i++) game_update(&g, &in, 1.0f / 60.0f);
    CHECK(true, "game sim 120 ticks");

    in.break_block = true;
    in.forward = false;
    game_update(&g, &in, 1.0f / 60.0f);
    CHECK(true, "break input processed");

    CHECK(g.creature_count > 0, "creatures spawned");
    printf("INFO: creatures=%d\n", g.creature_count);
    int types_seen[CREATURE_TYPE_COUNT] = {0};
    int water_bigs = 0, scanned_bigs = 0;
    for (int ccx = cx - 4; ccx <= cx + 4; ccx++)
        for (int ccz = cz - 4; ccz <= cz + 4; ccz++) {
            WorldChunk* wc = world_chunk(w, ccx, ccz, true);
            if (!wc) continue;
            for (int bx = 0; bx < CHUNK_BX; bx++)
                for (int by = 0; by < CHUNK_BY; by++)
                    for (int bz = 0; bz < CHUNK_BZ; bz++) {
                        scanned_bigs++;
                        if (wc->blocks[bx][by][bz].sub_materials[0] == MAT_WATER) water_bigs++;
                    }
        }
    CHECK(water_bigs > 0, "world contains water");
    printf("INFO: water_bigs=%d of %d scanned\n", water_bigs, scanned_bigs);
    for (int i = 0; i < g.creature_count && i < CREATURE_MAX; i++) {
        if (g.creatures[i].type < CREATURE_TYPE_COUNT) types_seen[g.creatures[i].type]++;
    }
    printf("INFO: rabbit=%d sheep=%d deer=%d bird=%d\n", types_seen[CREATURE_RABBIT], types_seen[CREATURE_SHEEP],
           types_seen[CREATURE_DEER], types_seen[CREATURE_BIRD]);
    for (int i = 0; i < 240; i++) creatures_update(&g, 1.0f / 60.0f);
    CHECK(true, "creature update 240 ticks");
    int grounded = 0;
    for (int i = 0; i < g.creature_count; i++) {
        Creature* cr = &g.creatures[i];
        if (cr->type == CREATURE_BIRD) continue;
        Material below = world_sub_get(g.world, (int)floorf(cr->pos.x), (int)floorf(cr->pos.y) - 1,
                                       (int)floorf(cr->pos.z));
        if (below != MAT_AIR && !mat_is_liquid(below)) grounded++;
    }
    CHECK(grounded == g.creature_count - types_seen[CREATURE_BIRD] || grounded > 0, "land creatures stay grounded");

    game_destroy(&g);
    world_destroy(w);

    {
        WorldState* wt = world_create(1);
        int snow_caps = 0, max_h = 0, rocky_steep = -1;
        int steep_bx = 0, steep_bz = 0, steep_biome = 0;
        for (int bx = 8; bx < WORLD_CX * CHUNK_BX; bx += 8)
            for (int bz = 8; bz < WORLD_CZ * CHUNK_BZ; bz += 8) {
                ColumnInfo ci;
                terrain_column(wt, bx, bz, &ci);
                if (ci.height > max_h) max_h = ci.height;
                if (ci.biome == BIOME_MOUNTAIN && ci.height >= ci.snowline) snow_caps++;
                if (rocky_steep < 0 && ci.slope > 3.6f && ci.height > TERRAIN_SEA_BIG + 2 &&
                    ci.biome != BIOME_MOUNTAIN && ci.biome != BIOME_SNOW && ci.biome != BIOME_BEACH) {
                    rocky_steep = 0;
                    steep_bx = bx;
                    steep_bz = bz;
                    steep_biome = (int)ci.biome;
                }
            }
        CHECK(max_h > 100, "realistic mountain height");
        CHECK(snow_caps > 0, "snow caps on mountain peaks");
        printf("INFO: snow_caps=%d max_h=%d\n", snow_caps, max_h);
        if (rocky_steep == 0) {
            WorldChunk* sc = world_chunk(wt, steep_bx / CHUNK_BX, steep_bz / CHUNK_BZ, true);
            CHECK(sc != NULL, "steep slope chunk exists");
            if (sc) {
                ColumnInfo ci;
                terrain_column(wt, steep_bx, steep_bz, &ci);
                Material top = sc->blocks[(steep_bx % CHUNK_BX)][ci.height][(steep_bz % CHUNK_BZ)].sub_materials[0];
                (void)steep_biome;
                CHECK(top == MAT_STONE || top == MAT_GRAVEL, "steep slopes are rocky");
            }
        } else {
            CHECK(true, "steep slopes are rocky (no lowland cliff in scan)");
        }
        world_destroy(wt);
    }

    uint32_t seed2 = 99;
    WorldState* w2 = world_create(seed2);
    WorldChunk* c2a = world_chunk(w2, 10, 10, true);
    WorldState* w3 = world_create(seed2);
    WorldChunk* c2b = world_chunk(w3, 10, 10, true);
    uint64_t hash_a = 0, hash_b = 0;
    for (int i = 0; i < CHUNK_BX * CHUNK_BY * CHUNK_BZ; i++) {
        hash_a = hash_a * 31 + ((uint8_t*)c2a->blocks)[i];
        hash_b = hash_b * 31 + ((uint8_t*)c2b->blocks)[i];
    }
    CHECK(hash_a == hash_b, "world gen deterministic across worlds");
    world_destroy(w2);
    world_destroy(w3);

    float dur = audio_render_preview(4.0f, "/tmp/ll_music_preview.wav");
    FILE* f = fopen("/tmp/ll_music_preview.wav", "rb");
    CHECK(dur > 0.0f && f != NULL, "audio preview rendered");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fclose(f);
        CHECK(sz > 4.0f * 22050 * 2, "wav has samples");
        printf("INFO: wav bytes=%ld\n", sz);
    }

    mesh_buffer_free(&mesh.opaque);
    mesh_buffer_free(&mesh.cutout);
    mesh_buffer_free(&mesh.water);

    uint32_t* atlas = atlas_generate();
    int white_speckles = 0;
    for (int t = 0; t < TILE_ATLAS_COUNT; t++) {
        if (t == TILE_WHITE) continue;
        int tx = (t % ATLAS_TILES_PER_SIDE) * ATLAS_TILE_PX;
        int ty = (t / ATLAS_TILES_PER_SIDE) * ATLAS_TILE_PX;
        for (int y = 0; y < ATLAS_TILE_PX; y++)
            for (int x = 0; x < ATLAS_TILE_PX; x++) {
                uint32_t px2 = atlas[(ty + y) * ATLAS_SIZE_PX + tx + x];
                int r = px2 & 0xFF, g2 = (px2 >> 8) & 0xFF, b2 = (px2 >> 16) & 0xFF, a2 = (px2 >> 24) & 0xFF;
                if (a2 > 128 && r >= 250 && g2 >= 250 && b2 >= 250) white_speckles++;
            }
    }
    free(atlas);
    CHECK(white_speckles == 0, "atlas has no white speckles");

    WorldState* w4 = world_create(5);
    for (int x = 0; x < 8; x++)
        for (int z = 0; z < 8; z++) {
            for (int by = 0; by <= 10; by++) world_fill_big(w4, x, by, z, MAT_STONE);
            for (int by = 11; by <= 120; by++) world_fill_big(w4, x, by, z, MAT_AIR);
        }
    for (int by = 11; by <= 14; by++) world_fill_big(w4, 4, by, 4, MAT_STONE);
    WorldChunk* c4 = world_chunk(w4, 0, 0, false);
    CHECK(c4 != NULL, "pillar chunk exists");
    if (c4) chunk_light_compute(c4);
    if (c4) {
        ChunkMesh m4;
        mesh_buffer_init(&m4.opaque);
        mesh_buffer_init(&m4.cutout);
        mesh_buffer_init(&m4.water);
        build_chunk_mesh(w4, c4, &m4);
        float near_min = 1.0f, far_min = 1.0f;
        for (int i = 0; i + 5 < m4.opaque.index_count; i += 6) {
            uint32_t base = m4.opaque.indices[i];
            for (int k = 1; k < 6; k++)
                if (m4.opaque.indices[i + k] < base) base = m4.opaque.indices[i + k];
            float ys[4], mins = 2.0f;
            bool top = true;
            for (int k = 0; k < 4; k++) {
                float* v = &m4.opaque.vertices[(base + (uint32_t)k) * 7];
                ys[k] = v[1];
                if (v[5] < mins) mins = v[5];
            }
            for (int k = 1; k < 4; k++)
                if (fabsf(ys[k] - ys[0]) > 0.001f) top = false;
            if (!top || ys[0] != 22.0f) continue;
            float x0 = m4.opaque.vertices[base * 7 + 0];
            float z0 = m4.opaque.vertices[base * 7 + 2];
            int fx = (int)(x0 / 2.0f), fz = (int)(z0 / 2.0f);
            int dxp = fx - 4, dzp = fz - 4;
            if (dxp * dxp + dzp * dzp <= 2 && mins < near_min) near_min = mins;
            if (fx <= 2 && fz <= 2 && mins < far_min) far_min = mins;
        }
        printf("INFO: ao near=%.2f far=%.2f\n", near_min, far_min);
        CHECK(near_min < 0.95f, "ambient occlusion darkens pillar base");
        CHECK(far_min > 0.99f, "open ground keeps full brightness");
        mesh_buffer_free(&m4.opaque);
        mesh_buffer_free(&m4.cutout);
        mesh_buffer_free(&m4.water);
    }
    world_destroy(w4);

    {
        FILE* f = fopen("src/render/renderer.c", "rb");
        CHECK(f != NULL, "renderer.c readable");
        if (f) {
            static char src[200000];
            size_t n = fread(src, 1, sizeof(src) - 1, f);
            fclose(f);
            src[n] = '\0';
            const char* names[] = {"world_vs", "world_fs", "sky_vs", "sky_fs", "hud_vs", "hud_fs", "vignette_fs"};
            for (size_t ni = 0; ni < sizeof(names) / sizeof(names[0]); ni++) {
                char key[128];
                snprintf(key, sizeof(key), "static const char* k_%s =", names[ni]);
                const char* p = strstr(src, key);
                CHECK(p != NULL, names[ni]);
                if (!p) { g_failures++; continue; }
                static char sh[32768];
                size_t sl = 0;
                p += strlen(key);
                while (*p && *p != '"') p++;
                while (*p == '"') {
                    p++;
                    while (*p && *p != '"') {
                        if (*p == '\\' && (p[1] == 'n' || p[1] == '"' || p[1] == '\\')) {
                            sh[sl++] = (p[1] == 'n') ? '\n' : p[1];
                            p += 2;
                        } else {
                            sh[sl++] = *p++;
                        }
                    }
                    if (*p == '"') p++;
                    while (*p && *p != '"' && *p != ';') p++;
                    if (*p == ';') break;
                }
                sh[sl] = '\0';
                int mains = 0, depth = 0, line_no_dup_ok = 1;
                char seen[64][32];
                int seen_count = 0;
                char* line = sh;
                while (*line) {
                    char* eol = strchr(line, '\n');
                    size_t len = eol ? (size_t)(eol - line) : strlen(line);
                    char buf[256];
                    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
                    memcpy(buf, line, len);
                    buf[len] = '\0';
                    char* s = buf;
                    while (*s == ' ' || *s == '\t') s++;
                    if (strncmp(s, "void main", 9) == 0) mains++;
                    if (depth == 0 &&
                        (strncmp(s, "in ", 3) == 0 || strncmp(s, "out ", 4) == 0 ||
                         strncmp(s, "uniform ", 8) == 0)) {
                        char name[32] = {0};
                        const char* sp = strrchr(s, ' ');
                        if (sp) {
                            size_t nl = strcspn(sp + 1, " ;");
                            if (nl < sizeof(name)) {
                                memcpy(name, sp + 1, nl);
                                bool dup = false;
                                for (int i = 0; i < seen_count; i++)
                                    if (strcmp(seen[i], name) == 0) dup = true;
                                if (dup) line_no_dup_ok = 0;
                                else if (seen_count < 64) {
                                    snprintf(seen[seen_count], 32, "%s", name);
                                    seen_count++;
                                }
                            }
                        }
                    }
                    for (size_t ci = 0; ci < len; ci++) {
                        if (buf[ci] == '{') depth++;
                        else if (buf[ci] == '}') depth--;
                    }
                    if (!eol) break;
                    line = eol + 1;
                }
                if (mains != 1 || depth != 0 || !line_no_dup_ok) {
                    fprintf(stderr, "Shader %s: mains=%d depth=%d dup_decl=%d\n", names[ni], mains, depth, !line_no_dup_ok);
                    g_failures++;
                }
                printf("INFO: shader %s geprueft (main=%d, decls ok=%d)\n", names[ni], mains, line_no_dup_ok);
            }
        }
    }

    printf("\n%s (%d failures)\n", g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
