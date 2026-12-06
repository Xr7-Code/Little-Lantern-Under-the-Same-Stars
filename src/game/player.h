#ifndef LL_PLAYER_H
#define LL_PLAYER_H

#include "../world/world.h"

struct Input;
struct Inventory;

typedef struct {
    vec3 pos;
    vec3 vel;
    float yaw, pitch;
    bool on_ground;
    bool in_water;
    bool flying;
    bool build_1x1x1;
    float coldness;
    int selected;
    bool sitting;
} PlayerState;

void player_init(PlayerState* p, vec3 spawn);
void player_update(WorldState* w, PlayerState* p, const struct Input* in, float dt);
bool player_break_block(WorldState* w, PlayerState* p, struct Inventory* inv);
bool player_place_block(WorldState* w, PlayerState* p, struct Inventory* inv);
bool player_aabb_overlaps_block(const PlayerState* p, int x, int y, int z);

#endif
