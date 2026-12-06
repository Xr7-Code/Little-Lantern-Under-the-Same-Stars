#ifndef LL_WEATHER_H
#define LL_WEATHER_H

#include "../core/util.h"
#include "player.h"
#include "../world/world.h"

typedef enum {
    WEATHER_CLEAR = 0,
    WEATHER_OVERCAST,
    WEATHER_RAIN,
    WEATHER_SNOWFALL
} WeatherType;

typedef struct {
    WeatherType type;
    WeatherType next_type;
    float crossfade;
    float timer;
    float wind;
    float snow_intensity;
} WeatherState;

void weather_init(WeatherState* ws);
void weather_update(WeatherState* ws, PlayerState* p, WorldState* w, float dt);

#endif
