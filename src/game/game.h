#ifndef LL_GAME_H
#define LL_GAME_H

#include "../world/world.h"
#include "player.h"
#include "inventory.h"
#include "followers.h"
#include "creatures.h"
#include "weather.h"

extern float g_time_of_day;

typedef struct Input {
    bool forward, back, left, right;
    bool jump, sneak, sprint;
    bool break_block, place_block;
    bool feed_fox;
    float look_dx, look_dy;
    int hotbar_select;
    bool toggle_mode;
    bool toggle_fly;
    float move_scale;
} Input;

typedef struct GameState {
    WorldState* world;
    PlayerState player;
    Inventory inventory;
    FoxCompanion fox;
    ForestGuardian guardians[8];
    int guardian_count;
    Creature creatures[CREATURE_MAX];
    int creature_count;
    WeatherState weather;
    float time_of_day;
    float day_speed;
    char hint[128];
    float hint_timer;
    float tree_damage_accum;
} GameState;

void game_init(GameState* g, uint32_t seed);
void game_destroy(GameState* g);
void game_update(GameState* g, const Input* in, float dt);
vec3 game_player_eye(const GameState* g);

#endif
