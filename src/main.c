#include "platform/platform.h"
#include "render/renderer.h"
#include "render/gl_loader.h"
#include "game/game.h"
#include <stdio.h>

static void collect_input(Platform* plt, Input* in, GameState* g) {
    memset(in, 0, sizeof(*in));
    in->forward = platform_key_down(plt, LL_KEY_W);
    in->back = platform_key_down(plt, LL_KEY_S);
    in->left = platform_key_down(plt, LL_KEY_A);
    in->right = platform_key_down(plt, LL_KEY_D);
    in->jump = platform_key_down(plt, LL_KEY_SPACE);
    in->sneak = platform_key_down(plt, LL_KEY_SHIFT);
    in->sprint = platform_key_down(plt, LL_KEY_CTRL);
    in->break_block = platform_mouse_pressed(plt, LL_MOUSE_LEFT);
    in->place_block = platform_mouse_pressed(plt, LL_MOUSE_RIGHT);
    in->feed_fox = platform_key_pressed(plt, LL_KEY_F);
    in->toggle_fly = platform_key_pressed(plt, LL_KEY_G);
    int wheel = platform_wheel_steps(plt);
    in->toggle_mode = wheel != 0;
    for (int i = 0; i < 9; i++)
        if (platform_key_pressed(plt, LL_KEY_1 + i)) in->hotbar_select = i;
    platform_get_mouse_delta(plt, &in->look_dx, &in->look_dy);
    (void)g;
}

int main(void) {
    Platform* plt = platform_init(1280, 720, "Little Lantern - Under the Same Stars");
    if (!plt) {
        fprintf(stderr, "Fenster konnte nicht erstellt werden\n");
        return 1;
    }
    if (!llgl_load(platform_gl_proc)) {
        fprintf(stderr, "OpenGL 3.3 wird nicht unterstuetzt\n");
        platform_shutdown(plt);
        return 1;
    }
    Renderer* r = renderer_create();
    if (!r) {
        fprintf(stderr, "Renderer-Initialisierung fehlgeschlagen\n");
        platform_shutdown(plt);
        return 1;
    }
    blocks_init();
    GameState g;
    game_init(&g, 1337u);

    double last = platform_time();
    while (!platform_should_close(plt)) {
        double now = platform_time();
        float dt = (float)(now - last);
        last = now;
        if (dt > 0.05f) dt = 0.05f;

        platform_poll_events(plt);
        if (platform_key_pressed(plt, LL_KEY_ESCAPE)) break;

        Input in;
        collect_input(plt, &in, &g);
        game_update(&g, &in, dt);

        int w, h;
        platform_get_framebuffer_size(plt, &w, &h);
        renderer_render(r, &g, w, h);
        platform_swap_buffers(plt);
    }

    game_destroy(&g);
    renderer_destroy(r);
    platform_shutdown(plt);
    return 0;
}
