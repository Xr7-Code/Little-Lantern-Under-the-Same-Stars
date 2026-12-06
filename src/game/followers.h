#ifndef LL_FOLLOWERS_H
#define LL_FOLLOWERS_H

#include "../world/world.h"
#include "player.h"

typedef enum {
    FOX_FOLLOW = 0,
    FOX_SIT,
    FOX_SLEEP,
    FOX_PLAY,
    FOX_SHELTER,
    FOX_HUNGRY
} FoxState;

typedef struct {
    vec3 pos;
    vec3 vel;
    float yaw;
    FoxState state;
    float state_timer;
    float hunger;
    float ear_drop;
    float tail_wag;
    bool curled;
} FoxCompanion;

typedef enum {
    GUARDIAN_CALM = 0,
    GUARDIAN_WARY,
    GUARDIAN_PUSHING
} GuardianState;

typedef struct {
    vec3 pos;
    float yaw;
    GuardianState state;
    float agitation;
    float wander_timer;
    vec3 wander_target;
} ForestGuardian;

void fox_init(FoxCompanion* f, vec3 pos);
void fox_update(FoxCompanion* f, WorldState* w, const PlayerState* p, float dt, char* hint, size_t hint_cap);
void fox_feed(FoxCompanion* f);

void guardian_init(ForestGuardian* g, vec3 pos);
void guardian_update(ForestGuardian* g, WorldState* w, PlayerState* p, float dt);

#endif
