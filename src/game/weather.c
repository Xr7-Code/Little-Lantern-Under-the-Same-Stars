#include "weather.h"
#include "../world/world.h"
#include "player.h"
#include "../core/noise.h"

float g_time_of_day = 0.3f;

void weather_init(WeatherState* ws) {
    memset(ws, 0, sizeof(*ws));
    ws->type = WEATHER_CLEAR;
    ws->timer = 90.0f;
}

static bool near_warmth(WorldState* w, const PlayerState* p) {
    int px = (int)floorf(p->pos.x), py = (int)floorf(p->pos.y), pz = (int)floorf(p->pos.z);
    for (int x = px - 4; x <= px + 4; x++)
        for (int y = py - 3; y <= py + 3; y++)
            for (int z = pz - 4; z <= pz + 4; z++) {
                Material m = world_sub_get(w, x, y, z);
                if (m == MAT_TORCH || m == MAT_LANTERN || m == MAT_EMBER || m == MAT_FURNACE) return true;
            }
    return false;
}

static bool sheltered_above(WorldState* w, const PlayerState* p) {
    int px = (int)floorf(p->pos.x), pz = (int)floorf(p->pos.z);
    int open = 0;
    for (int y = (int)floorf(p->pos.y) + 4; y < WORLD_SUB_Y; y++) {
        Material m = world_sub_get(w, px, y, pz);
        if (m != MAT_AIR && !mat_is_cutout(m) && !mat_is_liquid(m)) open++;
        if (open >= 2) return true;
    }
    return false;
}

void weather_update(WeatherState* ws, PlayerState* p, WorldState* w, float dt) {
    bool cold_biome = false;
    int px0 = (int)floorf(p->pos.x), pz0 = (int)floorf(p->pos.z);
    for (int y = WORLD_SUB_Y - 1; y > 0; y--) {
        Material m = world_sub_get(w, px0, y, pz0);
        if (m != MAT_AIR) {
            cold_biome = (m == MAT_SNOW || m == MAT_ICE);
            break;
        }
    }

    ws->timer -= dt;
    if (ws->timer <= 0) {
        uint32_t roll = noise_hash2(0x917Du, (int)ws->timer, (int)(ws->crossfade * 100));
        switch (ws->type) {
            case WEATHER_CLEAR:
                ws->next_type = (roll % 3 == 0) ? WEATHER_OVERCAST : WEATHER_CLEAR;
                break;
            case WEATHER_OVERCAST:
                ws->next_type = (roll % 2 == 0) ? (cold_biome ? WEATHER_SNOWFALL : WEATHER_RAIN) : WEATHER_CLEAR;
                break;
            case WEATHER_RAIN:
            case WEATHER_SNOWFALL:
                ws->next_type = WEATHER_OVERCAST;
                break;
        }
        ws->type = ws->next_type;
        ws->timer = 60.0f + (float)(roll % 90);
    }

    ws->crossfade = ll_clampf(ws->crossfade + dt * 0.08f, 0.0f, 1.0f);
    ws->wind = 0.4f + 0.3f * sinf(ws->timer * 0.35f);

    bool night = g_time_of_day < 0.22f || g_time_of_day > 0.80f;

    float target_cold = 0.0f;
    if (cold_biome) target_cold += 0.45f;
    if (ws->type == WEATHER_SNOWFALL || ws->type == WEATHER_RAIN) target_cold += 0.2f;
    if (night) target_cold += 0.15f;
    if (near_warmth(w, p)) target_cold -= 0.7f;
    if (sheltered_above(w, p)) target_cold *= 0.55f;
    target_cold = ll_clampf(target_cold, 0.0f, 1.0f);
    p->coldness = ll_lerp(p->coldness, target_cold, ll_clampf(dt * 0.05f, 0.0f, 1.0f));

    ws->snow_intensity = ws->type == WEATHER_SNOWFALL ? 1.0f : (ws->type == WEATHER_RAIN ? 0.8f : 0.0f);
}
