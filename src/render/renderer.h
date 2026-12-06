#ifndef LL_RENDERER_H
#define LL_RENDERER_H

#include "../core/util.h"
#include "mesh.h"
#include "../game/game.h"

typedef struct Renderer Renderer;

Renderer* renderer_create(void);
void renderer_destroy(Renderer* r);
void renderer_render(Renderer* r, GameState* g, int width, int height);

#endif
