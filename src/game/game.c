#include "game.h"
#include "../gen/terrain.h"
#include "../audio/audio.h"
#include "../core/noise.h"
#include <stdarg.h>
#include <stdio.h>

#define LOAD_RADIUS 4

static int ground_height_world(WorldState* w, int x, int z) {
    for (int y = WORLD_SUB_Y - 1; y > 0; y--) {
        Material m = world_sub_get(w, x, y, z);
        if (m != MAT_AIR && !mat_is_liquid(m) && !mat_is_cutout(m)) return y + 1;
    }
    return SEA_LEVEL;
}

void game_init(GameState* g, uint32_t seed) {
    memset(g, 0, sizeof(*g));
    g->world = world_create(seed);
    g->day_speed = 1.0f / 600.0f;
    g->time_of_day = 0.30f;
    g_time_of_day = g->time_of_day;

    int cx = WORLD_CX / 2, cz = WORLD_CZ / 2;
    int spawn_x = cx * CHUNK_BX * SUB_PER_BIG + 8;
    int spawn_z = cz * CHUNK_BZ * SUB_PER_BIG + 8;
    int gy = ground_height_world(g->world, spawn_x, spawn_z);
    vec3 spawn = {(float)spawn_x + 0.5f, (float)gy + 0.2f, (float)spawn_z + 0.5f};
    player_init(&g->player, spawn);
    inventory_init(&g->inventory);
    fox_init(&g->fox, vec3_add(spawn, (vec3){2.5f, 0, 1.5f}));
    g->fox.pos.y = (float)ground_height_world(g->world, (int)g->fox.pos.x, (int)g->fox.pos.z);

    weather_init(&g->weather);
    audio_init(22050);

    for (int i = 0; i < 8; i++) {
        int gx = spawn_x + (int)(noise_hash2(seed ^ 0x61u, i, 7) % 96) - 48;
        int gz = spawn_z + (int)(noise_hash2(seed ^ 0x62u, i, 13) % 96) - 48;
        int gy2 = ground_height_world(g->world, gx, gz);
        ColumnInfo ci;
        terrain_column(g->world, gx >> 1, gz >> 1, &ci);
        if (ci.biome == BIOME_FOREST_OAK || ci.biome == BIOME_FOREST_PINE) {
            guardian_init(&g->guardians[g->guardian_count], (vec3){(float)gx, (float)gy2, (float)gz});
            g->guardian_count++;
        }
    }

    creatures_spawn(g);
}

void game_destroy(GameState* g) {
    world_destroy(g->world);
    audio_shutdown();
}

static void stream_chunks(GameState* g) {
    WorldState* w = g->world;
    int pcx = ((int)g->player.pos.x) / (CHUNK_BX * SUB_PER_BIG);
    int pcz = ((int)g->player.pos.z) / (CHUNK_BZ * SUB_PER_BIG);
    for (int dz = -LOAD_RADIUS; dz <= LOAD_RADIUS; dz++)
        for (int dx = -LOAD_RADIUS; dx <= LOAD_RADIUS; dx++) {
            if (dx * dx + dz * dz > LOAD_RADIUS * LOAD_RADIUS + 2) continue;
            world_chunk(w, pcx + dx, pcz + dz, true);
        }
    for (int cx = 0; cx < WORLD_CX; cx++)
        for (int cz = 0; cz < WORLD_CZ; cz++) {
            WorldChunk* c = w->chunks[cx][cz];
            if (!c) continue;
            int ddx = cx - pcx, ddz = cz - pcz;
            if (ddx * ddx + ddz * ddz > (LOAD_RADIUS + 3) * (LOAD_RADIUS + 3)) {
                chunk_destroy(c);
                w->chunks[cx][cz] = NULL;
            }
        }
}

static void game_hint(GameState* g, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(g->hint, sizeof(g->hint), fmt, args);
    va_end(args);
    g->hint[127] = 0;
    g->hint_timer = 4.0f;
}

void game_update(GameState* g, const Input* in, float dt) {
    stream_chunks(g);

    PlayerState* p = &g->player;
    vec3 before = p->pos;
    player_update(g->world, p, in, dt);
    p->yaw += in->look_dx * 0.0025f;
    p->pitch = ll_clampf(p->pitch - in->look_dy * 0.0025f, -1.55f, 1.55f);

    float moved = vec3_len(vec3_sub(p->pos, before)) / (dt > 0 ? dt : 1);
    if (in->break_block) {
        if (player_break_block(g->world, p, &g->inventory)) {
            g->tree_damage_accum += 1.0f;
            audio_play_note(160.0f, 0.12f, 0.35f, 0);
        }
    }
    if (in->place_block) {
        if (player_place_block(g->world, p, &g->inventory)) audio_play_note(240.0f, 0.1f, 0.3f, 0);
    }
    if (in->feed_fox) {
        if (vec3_len(vec3_sub(p->pos, g->fox.pos)) < 5.0f) {
            Material food = inventory_count(&g->inventory, MAT_LEAVES_APPLE) > 0 ? MAT_LEAVES_APPLE : MAT_CLOTH_RED;
            if (inventory_take(&g->inventory, food, 1)) {
                fox_feed(&g->fox);
                game_hint(g, "Der Fuchs frisst gluecklich");
                audio_play_note(520.0f, 0.3f, 0.4f, 0);
            }
        }
    }
    if (in->toggle_mode) p->build_1x1x1 = !p->build_1x1x1;
    if (in->toggle_fly) p->flying = !p->flying;
    if (in->hotbar_select >= 0) p->selected = in->hotbar_select;

    (void)moved;
    fox_update(&g->fox, g->world, p, dt, g->hint, sizeof(g->hint));
    for (int i = 0; i < g->guardian_count; i++) guardian_update(&g->guardians[i], g->world, p, dt);
    creatures_update(g, dt);

    if (g->tree_damage_accum > 6.0f) {
        for (int i = 0; i < g->guardian_count; i++) {
            float d = vec3_len(vec3_sub(g->guardians[i].pos, p->pos));
            if (d < 48.0f) g->guardians[i].agitation = ll_clampf(g->guardians[i].agitation + 0.25f, 0, 1);
        }
        g->tree_damage_accum = 0.0f;
        game_hint(g, "Die Waldwaechter sind unruhig - pflanze nach");
    }
    if (g->hint_timer > 0) g->hint_timer -= dt;

    g->time_of_day += g->day_speed * dt;
    if (g->time_of_day >= 1.0f) g->time_of_day -= 1.0f;
    g_time_of_day = g->time_of_day;

    weather_update(&g->weather, p, g->world, dt);
    audio_set_weather(g->weather.type == WEATHER_CLEAR ? 0.0f : 1.0f);
    audio_set_time(g->time_of_day);
    audio_update(dt);
}

vec3 game_player_eye(const GameState* g) {
    return (vec3){g->player.pos.x, g->player.pos.y + 3.1f, g->player.pos.z};
}
