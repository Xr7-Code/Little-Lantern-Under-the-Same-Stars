#include "creatures.h"
#include "game.h"
#include "../gen/terrain.h"
#include "../core/noise.h"

static int ground_height_at(WorldState* w, int x, int z) {
    for (int y = WORLD_SUB_Y - 1; y > 0; y--) {
        Material m = world_sub_get(w, x, y, z);
        if (m != MAT_AIR && !mat_is_liquid(m) && !mat_is_cutout(m)) return y + 1;
    }
    return SEA_LEVEL;
}

static float creature_speed(CreatureType t) {
    switch (t) {
        case CREATURE_RABBIT: return 2.6f;
        case CREATURE_SHEEP: return 1.2f;
        case CREATURE_DEER: return 1.8f;
        case CREATURE_BIRD: return 3.4f;
        default: return 1.5f;
    }
}

static bool is_skittish(CreatureType t) {
    return t == CREATURE_RABBIT || t == CREATURE_DEER || t == CREATURE_BIRD;
}

static bool walkable(WorldState* w, int x, int y, int z) {
    Material below = world_sub_get(w, x, y - 1, z);
    Material at = world_sub_get(w, x, y, z);
    Material above = world_sub_get(w, x, y + 1, z);
    return !mat_is_liquid(below) && !mat_is_solid(at) && !mat_is_solid(above);
}

void creatures_spawn(GameState* g) {
    g->creature_count = 0;
    WorldState* w = g->world;
    int sx = (int)g->player.pos.x, sz = (int)g->player.pos.z;

    for (int i = 0; i < CREATURE_MAX * 6 && g->creature_count < CREATURE_MAX; i++) {
        int x = sx + (int)(noise_hash2(g->world->seed ^ 0xC1EAu, i, 1) % 240) - 120;
        int z = sz + (int)(noise_hash2(g->world->seed ^ 0xC1EAu, i, 2) % 240) - 120;
        int gy = ground_height_at(w, x, z);
        if (!walkable(w, x, gy, z)) continue;

        ColumnInfo ci;
        terrain_column(w, x >> 1, z >> 1, &ci);
        CreatureType type;
        uint32_t roll = noise_hash2(g->world->seed ^ 0xB1u, i, 3);
        if (ci.biome == BIOME_MEADOW)
            type = (roll % 3 == 0) ? CREATURE_SHEEP : ((roll % 3 == 1) ? CREATURE_RABBIT : CREATURE_BIRD);
        else if (ci.biome == BIOME_FOREST_OAK || ci.biome == BIOME_FOREST_PINE)
            type = (roll % 3 == 0) ? CREATURE_DEER : ((roll % 3 == 1) ? CREATURE_RABBIT : CREATURE_BIRD);
        else if (ci.biome == BIOME_SNOW)
            type = (roll % 2 == 0) ? CREATURE_RABBIT : CREATURE_BIRD;
        else if (ci.biome == BIOME_MOUNTAIN)
            type = (roll % 4 == 0) ? CREATURE_DEER : CREATURE_BIRD;
        else
            continue;

        Creature* c = &g->creatures[g->creature_count++];
        memset(c, 0, sizeof(*c));
        c->type = type;
        c->pos = (vec3){(float)x + 0.5f, (float)gy, (float)z + 0.5f};
        c->yaw = (float)(roll % 628) / 100.0f;
        c->timer = 1.0f + (float)(roll % 40) / 10.0f;
        c->fly_angle = c->yaw;
    }
}

void creatures_update(GameState* g, float dt) {
    PlayerState* p = &g->player;
    WorldState* w = g->world;

    for (int i = 0; i < g->creature_count; i++) {
        Creature* c = &g->creatures[i];
        c->phase += dt * (c->moving ? 9.0f : 1.5f);

        if (c->type == CREATURE_BIRD) {
            c->fly_angle += dt * 0.5f;
            float cx = c->pos.x, cz = c->pos.z;
            vec3 next = {cx + cosf(c->fly_angle) * creature_speed(CREATURE_BIRD) * dt, 0,
                         cz - sinf(c->fly_angle) * creature_speed(CREATURE_BIRD) * dt};
            float target_y = (float)ground_height_at(w, (int)floorf(next.x), (int)floorf(next.z)) + 7.0f +
                             sinf(c->phase * 0.3f) * 1.5f;
            c->pos.x = next.x;
            c->pos.z = next.z;
            c->pos.y = ll_lerp(c->pos.y, target_y, ll_clampf(dt * 1.5f, 0.0f, 1.0f));
            c->yaw = c->fly_angle + 1.5708f;
            c->moving = true;
            continue;
        }

        vec3 to_player = vec3_sub(p->pos, c->pos);
        float pdist = vec3_len(to_player);
        if (is_skittish(c->type) && pdist < 7.0f && c->flee_timer <= 0.0f) {
            c->flee_timer = 2.5f;
            c->yaw = atan2f(-to_player.x, to_player.z);
        }
        c->flee_timer -= dt;

        c->timer -= dt;
        if (c->timer <= 0) {
            c->timer = 2.0f + (float)(noise_hash2(0x7A11u, i * 13 + (int)c->pos.x, (int)c->pos.z) % 40) / 10.0f;
            uint32_t roll = noise_hash2(0x7A12u, (int)c->timer * 100, i);
            if (c->type == CREATURE_SHEEP && roll % 3 == 0) {
                c->moving = false;
            } else {
                c->moving = true;
                c->yaw = (float)(roll % 628) / 100.0f;
            }
        }
        if (c->flee_timer > 0.0f) c->moving = true;

        float speed = creature_speed(c->type) * (c->flee_timer > 0.0f ? 3.2f : 1.0f);
        if (c->moving) {
            vec3 dir = {-sinf(c->yaw), 0.0f, cosf(c->yaw)};
            vec3 next = vec3_add(c->pos, vec3_scale(dir, speed * dt));
            int nx = (int)floorf(next.x), nz = (int)floorf(next.z);
            int gy = ground_height_at(w, nx, nz);
            if (walkable(w, nx, gy, nz) && gy - (int)c->pos.y <= 2) {
                c->pos.x = next.x;
                c->pos.z = next.z;
                c->pos.y = ll_lerp(c->pos.y, (float)gy, ll_clampf(9.0f * dt, 0.0f, 1.0f));
            } else {
                c->yaw += 2.1f;
                c->timer = 0.3f;
            }
        } else {
            c->pos.y = ll_lerp(c->pos.y, (float)ground_height_at(w, (int)floorf(c->pos.x), (int)floorf(c->pos.z)),
                               ll_clampf(9.0f * dt, 0.0f, 1.0f));
        }

        if (pdist > 170.0f) {
            int gx = (int)p->pos.x + (int)(noise_hash2(0x51u, i, (int)c->timer) % 160) - 80;
            int gz = (int)p->pos.z + (int)(noise_hash2(0x52u, i, (int)c->timer) % 160) - 80;
            int gy = ground_height_at(w, gx, gz);
            if (walkable(w, gx, gy, gz)) {
                c->pos = (vec3){(float)gx + 0.5f, (float)gy, (float)gz + 0.5f};
                c->flee_timer = 0.0f;
            }
        }
    }
}
