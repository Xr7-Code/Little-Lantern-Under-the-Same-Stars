#include "player.h"
#include "game.h"
#include "inventory.h"

#define PLAYER_HALF_W 0.35f
#define PLAYER_H 3.6f
#define PLAYER_EYE 3.1f
#define GRAVITY 40.0f
#define JUMP_VEL 13.5f
#define STEP_HEIGHT 1.0f
#define WALK_SPEED 8.6f
#define SPRINT_SPEED 13.0f
#define SNEAK_SPEED 3.4f
#define FLY_SPEED 18.0f
#define REACH 9.0f

void player_init(PlayerState* p, vec3 spawn) {
    memset(p, 0, sizeof(*p));
    p->pos = spawn;
    p->yaw = 0.8f;
    p->pitch = -0.15f;
    p->selected = 0;
}

static bool solid_at(WorldState* w, int x, int y, int z) {
    return mat_is_solid(world_sub_get(w, x, y, z));
}

static bool box_collides(WorldState* w, vec3 pos) {
    int x0 = (int)floorf(pos.x - PLAYER_HALF_W), x1 = (int)floorf(pos.x + PLAYER_HALF_W);
    int y0 = (int)floorf(pos.y), y1 = (int)floorf(pos.y + PLAYER_H - 0.01f);
    int z0 = (int)floorf(pos.z - PLAYER_HALF_W), z1 = (int)floorf(pos.z + PLAYER_HALF_W);
    for (int x = x0; x <= x1; x++)
        for (int y = y0; y <= y1; y++)
            for (int z = z0; z <= z1; z++)
                if (solid_at(w, x, y, z)) return true;
    return false;
}

bool player_aabb_overlaps_block(const PlayerState* p, int x, int y, int z) {
    return p->pos.x + PLAYER_HALF_W > (float)x && p->pos.x - PLAYER_HALF_W < (float)(x + 1) &&
           p->pos.y + PLAYER_H > (float)y && p->pos.y < (float)(y + 1) &&
           p->pos.z + PLAYER_HALF_W > (float)z && p->pos.z - PLAYER_HALF_W < (float)(z + 1);
}

static bool try_step_up(WorldState* w, PlayerState* p, float dx, float dz) {
    vec3 raised = p->pos;
    raised.y += STEP_HEIGHT;
    if (box_collides(w, raised)) return false;
    vec3 stepped = raised;
    stepped.x += dx;
    stepped.z += dz;
    if (box_collides(w, stepped)) return false;
    p->pos = stepped;
    return true;
}

static void move_axis(WorldState* w, PlayerState* p, float dx, float dy, float dz, bool was_ground) {
    vec3 step = p->pos;
    step.x += dx;
    if (!box_collides(w, step)) p->pos = step;
    else if (was_ground && (dx != 0.0f || dz != 0.0f) && try_step_up(w, p, dx, 0.0f)) ;
    else p->vel.x = 0;
    step = p->pos;
    step.z += dz;
    if (!box_collides(w, step)) p->pos = step;
    else if (was_ground && (dx != 0.0f || dz != 0.0f) && try_step_up(w, p, 0.0f, dz)) ;
    else p->vel.z = 0;
    step = p->pos;
    step.y += dy;
    if (!box_collides(w, step)) p->pos = step;
    else {
        if (dy < 0) p->on_ground = true;
        p->vel.y = 0;
    }
}

void player_update(WorldState* w, PlayerState* p, const Input* in, float dt) {
    float yaw = p->yaw;
    vec3 fwd = {-sinf(yaw), 0.0f, cosf(yaw)};
    vec3 right = {-cosf(yaw), 0.0f, -sinf(yaw)};
    float speed = in->sneak ? SNEAK_SPEED : (in->sprint ? SPRINT_SPEED : WALK_SPEED);
    if (p->coldness > 0.75f) speed *= 0.6f;

    vec3 wish = {0, 0, 0};
    if (in->forward) wish = vec3_add(wish, fwd);
    if (in->back) wish = vec3_sub(wish, fwd);
    if (in->right) wish = vec3_add(wish, right);
    if (in->left) wish = vec3_sub(wish, right);
    if (vec3_len(wish) > 0.001f) wish = vec3_scale(vec3_norm(wish), speed);

    int feet = world_sub_get(w, (int)floorf(p->pos.x), (int)floorf(p->pos.y + 0.5f), (int)floorf(p->pos.z));
    int head = world_sub_get(w, (int)floorf(p->pos.x), (int)floorf(p->pos.y + PLAYER_EYE), (int)floorf(p->pos.z));
    p->in_water = mat_is_liquid(feet) || mat_is_liquid(head);

    if (p->flying) {
        p->vel.x = wish.x;
        p->vel.z = wish.z;
        p->vel.y = 0;
        if (in->jump) p->vel.y = FLY_SPEED * 0.7f;
        if (in->sneak) p->vel.y = -FLY_SPEED * 0.7f;
    } else if (p->in_water) {
        p->vel.x = vec3_scale(wish, 0.55f).x;
        p->vel.z = vec3_scale(wish, 0.55f).z;
        p->vel.y -= GRAVITY * 0.25f * dt;
        if (p->vel.y < -3.0f) p->vel.y = -3.0f;
        if (in->jump) p->vel.y = 4.0f;
    } else {
        float accel = p->on_ground ? 14.0f : 5.0f;
        p->vel.x = ll_lerp(p->vel.x, wish.x, ll_clampf(accel * dt, 0, 1));
        p->vel.z = ll_lerp(p->vel.z, wish.z, ll_clampf(accel * dt, 0, 1));
        p->vel.y -= GRAVITY * dt;
        if (p->vel.y < -50.0f) p->vel.y = -50.0f;
        if (in->jump && p->on_ground) {
            p->vel.y = JUMP_VEL;
            p->on_ground = false;
        }
    }

    bool was_ground = p->on_ground;
    p->on_ground = false;
    move_axis(w, p, p->vel.x * dt, p->vel.y * dt, p->vel.z * dt, was_ground);
    if (p->pos.y < -20.0f) {
        p->pos.y = (float)(WORLD_SUB_Y - 8);
        p->vel.y = 0;
    }
}

static vec3 eye_dir(const PlayerState* p) {
    float cp = cosf(p->pitch);
    return (vec3){-sinf(p->yaw) * cp, sinf(p->pitch), cosf(p->yaw) * cp};
}

vec3 player_eye_pos(const PlayerState* p) {
    return (vec3){p->pos.x, p->pos.y + PLAYER_EYE, p->pos.z};
}

bool player_break_block(WorldState* w, PlayerState* p, Inventory* inv) {
    RayHit hit;
    if (!world_raycast(w, player_eye_pos(p), eye_dir(p), REACH, &hit)) return false;
    if (p->build_1x1x1) {
        if (!world_sub_set(w, hit.x, hit.y, hit.z, MAT_AIR)) return false;
        inventory_add(inv, hit.mat, 1);
        return true;
    }
    int bx = hit.x >> 1, by = hit.y >> 1, bz = hit.z >> 1;
    Material dropped = MAT_AIR;
    for (int i = 0; i < 8; i++) {
        int sx = bx * 2 + (i & 1);
        int sy = by * 2 + ((i >> 2) & 1);
        int sz = bz * 2 + ((i >> 1) & 1);
        Material m = world_sub_get(w, sx, sy, sz);
        if (m != MAT_AIR) {
            if (dropped == MAT_AIR) dropped = m;
            world_sub_set(w, sx, sy, sz, MAT_AIR);
        }
    }
    if (dropped != MAT_AIR) inventory_add(inv, dropped, 1);
    return true;
}

bool player_place_block(WorldState* w, PlayerState* p, Inventory* inv) {
    RayHit hit;
    if (!world_raycast(w, player_eye_pos(p), eye_dir(p), REACH, &hit)) return false;
    Material sel = inventory_selected(inv, p->selected);
    if (sel == MAT_AIR) return false;

    if (p->build_1x1x1) {
        int x = hit.x + hit.nx, y = hit.y + hit.ny, z = hit.z + hit.nz;
        if (world_sub_get(w, x, y, z) != MAT_AIR) return false;
        if (mat_is_solid(sel) && player_aabb_overlaps_block(p, x, y, z)) return false;
        if (!inventory_take(inv, sel, 1)) return false;
        return world_sub_set(w, x, y, z, sel);
    }

    int bx = (hit.x + hit.nx) >> 1, by = (hit.y + hit.ny) >> 1, bz = (hit.z + hit.nz) >> 1;
    for (int i = 0; i < 8; i++) {
        int x = bx * 2 + (i & 1);
        int y = by * 2 + ((i >> 2) & 1);
        int z = bz * 2 + ((i >> 1) & 1);
        if (world_sub_get(w, x, y, z) != MAT_AIR) return false;
        if (mat_is_solid(sel) && player_aabb_overlaps_block(p, x, y, z)) return false;
    }
    if (!inventory_take(inv, sel, 1)) return false;
    for (int i = 0; i < 8; i++) {
        int x = bx * 2 + (i & 1);
        int y = by * 2 + ((i >> 2) & 1);
        int z = bz * 2 + ((i >> 1) & 1);
        world_sub_set(w, x, y, z, sel);
    }
    return true;
}
