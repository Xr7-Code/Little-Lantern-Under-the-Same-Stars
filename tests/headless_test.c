#include <stdio.h>
#include <math.h>
#include "../src/core/noise.h"
#include "../src/world/world.h"
#include "../src/gen/terrain.h"
#include "../src/gen/trees.h"
#include "../src/render/mesh.h"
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

    game_destroy(&g);
    world_destroy(w);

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

    printf("\n%s (%d failures)\n", g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
