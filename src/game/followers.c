#include "followers.h"
#include "../core/noise.h"
#include <stdio.h>

static int ground_height(WorldState* w, int x, int z) {
    for (int y = WORLD_SUB_Y - 1; y > 0; y--) {
        Material m = world_sub_get(w, x, y, z);
        if (m != MAT_AIR && !mat_is_liquid(m) && !mat_is_cutout(m)) return y + 1;
    }
    return SEA_LEVEL;
}

void fox_init(FoxCompanion* f, vec3 pos) {
    memset(f, 0, sizeof(*f));
    f->pos = pos;
    f->state = FOX_FOLLOW;
}

void fox_feed(FoxCompanion* f) {
    f->hunger = 0.0f;
    if (f->state == FOX_HUNGRY || f->state == FOX_SIT) {
        f->state = FOX_PLAY;
        f->state_timer = 2.5f;
    }
}

static void fox_move(FoxCompanion* f, WorldState* w, vec3 target, float speed, float dt) {
    vec3 d = vec3_sub(target, f->pos);
    d.y = 0;
    float dist = vec3_len(d);
    if (dist < 0.4f) {
        f->vel.x = ll_lerp(f->vel.x, 0, 0.4f);
        f->vel.z = ll_lerp(f->vel.z, 0, 0.4f);
    } else {
        d = vec3_scale(d, 1.0f / dist);
        f->vel.x = ll_lerp(f->vel.x, d.x * speed, ll_clampf(6.0f * dt, 0, 1));
        f->vel.z = ll_lerp(f->vel.z, d.z * speed, ll_clampf(6.0f * dt, 0, 1));
        f->yaw = atan2f(-d.x, d.z);
        f->tail_wag += dt * 9.0f;
    }
    f->pos.x += f->vel.x * dt;
    f->pos.z += f->vel.z * dt;
    int gx = (int)floorf(f->pos.x), gz = (int)floorf(f->pos.z);
    int gy = ground_height(w, gx, gz);
    f->pos.y = ll_lerp(f->pos.y, (float)gy, ll_clampf(10.0f * dt, 0, 1));
}

void fox_update(FoxCompanion* f, WorldState* w, const PlayerState* p, float dt, char* hint, size_t hint_cap) {
    f->state_timer -= dt;
    f->hunger = ll_clampf(f->hunger + dt / 240.0f, 0.0f, 1.0f);
    f->ear_drop = ll_lerp(f->ear_drop, f->hunger > 0.7f ? 1.0f : 0.0f, dt * 2.0f);

    vec3 to_player = vec3_sub(p->pos, f->pos);
    float pdist = vec3_len(to_player);

    Material at_fox = world_sub_get(w, (int)floorf(f->pos.x), (int)floorf(f->pos.y + 1), (int)floorf(f->pos.z));
    bool wet = mat_is_liquid(at_fox);

    switch (f->state) {
        case FOX_FOLLOW:
            if (pdist > 4.0f) fox_move(f, w, p->pos, 9.0f, dt);
            else fox_move(f, w, p->pos, 0.0f, dt);
            if (pdist < 2.5f && f->hunger > 0.75f) f->state = FOX_HUNGRY;
            else if (pdist < 2.0f && f->state_timer <= 0) {
                f->state = (noise_hash2(0xF0A0u, (int)(f->pos.x * 4), (int)f->state_timer) % 2) ? FOX_SIT : FOX_PLAY;
                f->state_timer = 3.0f + (float)(f->hunger * 4.0f);
            }
            break;
        case FOX_SIT:
            if (pdist > 6.0f) f->state = FOX_FOLLOW;
            if (f->state_timer <= 0) f->state = FOX_FOLLOW;
            break;
        case FOX_SLEEP:
            if (pdist > 3.0f) f->state = FOX_FOLLOW;
            break;
        case FOX_PLAY:
            if (pdist > 1.5f) fox_move(f, w, p->pos, 5.0f, dt);
            if (f->state_timer <= 0) f->state = FOX_FOLLOW;
            break;
        case FOX_SHELTER:
            fox_move(f, w, p->pos, 10.0f, dt);
            if (pdist < 2.0f) f->state = FOX_SIT;
            break;
        case FOX_HUNGRY:
            fox_move(f, w, p->pos, 4.0f, dt);
            if (pdist < 3.5f && hint && hint_cap > 0) {
                snprintf(hint, hint_cap, "Der Fuchs ist hungrig - druecke F mit Beeren oder Aepfeln");
                hint[127] = 0;
            }
            if (f->state_timer <= 0 && f->hunger < 0.6f) f->state = FOX_FOLLOW;
            break;
    }

    if (f->state != FOX_SLEEP && f->state != FOX_SIT && (wet || pdist > 24.0f)) {
        f->pos = vec3_add(p->pos, (vec3){sinf(p->yaw) * 2.0f, 0, cosf(p->yaw) * 2.0f});
        f->pos.y = (float)ground_height(w, (int)floorf(f->pos.x), (int)floorf(f->pos.z));
    }
    f->curled = f->state == FOX_SLEEP || f->state == FOX_SIT;
}

void guardian_init(ForestGuardian* g, vec3 pos) {
    memset(g, 0, sizeof(*g));
    g->pos = pos;
    g->state = GUARDIAN_CALM;
}

void guardian_update(ForestGuardian* g, WorldState* w, PlayerState* p, float dt) {
    g->agitation = ll_clampf(g->agitation - dt * 0.02f, 0.0f, 1.0f);
    g->wander_timer -= dt;

    if (g->agitation > 0.65f) g->state = GUARDIAN_PUSHING;
    else if (g->agitation > 0.3f) g->state = GUARDIAN_WARY;
    else g->state = GUARDIAN_CALM;

    vec3 target;
    if (g->state == GUARDIAN_PUSHING) {
        target = p->pos;
        vec3 d = vec3_sub(p->pos, g->pos);
        float dist = vec3_len(d);
        if (dist < 4.0f) {
            d = vec3_norm(d);
            p->vel = vec3_add(p->vel, vec3_scale(d, 9.0f));
        }
    } else {
        if (g->wander_timer <= 0) {
            g->wander_timer = 4.0f + (float)(noise_hash2(0x61u, (int)g->pos.x, (int)g->pos.z) % 5);
            float a = (float)(noise_hash2(0x62u, (int)g->wander_timer * 100, (int)g->pos.y) % 628) / 100.0f;
            g->wander_target = vec3_add(g->pos, (vec3){sinf(a) * 8.0f, 0, cosf(a) * 8.0f});
        }
        target = g->wander_target;
    }

    vec3 d = vec3_sub(target, g->pos);
    d.y = 0;
    float dist = vec3_len(d);
    float speed = g->state == GUARDIAN_PUSHING ? 3.2f : 1.4f;
    if (dist > 1.0f) {
        d = vec3_scale(d, 1.0f / dist);
        g->pos.x += d.x * speed * dt;
        g->pos.z += d.z * speed * dt;
        g->yaw = atan2f(-d.x, d.z);
    }
    g->pos.y = ll_lerp(g->pos.y, (float)ground_height(w, (int)floorf(g->pos.x), (int)floorf(g->pos.z)), dt * 3.0f);
}
