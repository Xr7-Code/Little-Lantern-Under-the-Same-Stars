#ifndef LL_CREATURES_H
#define LL_CREATURES_H

#include "../world/world.h"
#include "player.h"

#define CREATURE_MAX 24

typedef enum {
    CREATURE_RABBIT = 0,
    CREATURE_SHEEP,
    CREATURE_DEER,
    CREATURE_BIRD,
    CREATURE_TYPE_COUNT
} CreatureType;

typedef struct {
    CreatureType type;
    vec3 pos;
    vec3 vel;
    float yaw;
    float timer;
    float phase;
    float fly_angle;
    float flee_timer;
    bool moving;
} Creature;

typedef struct GameState GameState;

void creatures_spawn(GameState* g);
void creatures_update(GameState* g, float dt);

#endif
