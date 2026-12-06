#ifndef LL_PLATFORM_H
#define LL_PLATFORM_H

#include "../core/util.h"

typedef struct Platform Platform;

Platform* platform_init(int width, int height, const char* title);
void platform_shutdown(Platform* p);
bool platform_should_close(const Platform* p);
void platform_poll_events(Platform* p);
void platform_swap_buffers(Platform* p);
void* platform_gl_proc(const char* name);
void platform_get_mouse_delta(Platform* p, float* dx, float* dy);
void platform_get_framebuffer_size(const Platform* p, int* w, int* h);
bool platform_key_down(const Platform* p, int key);
bool platform_key_pressed(const Platform* p, int key);
bool platform_mouse_pressed(const Platform* p, int button);
int platform_wheel_steps(Platform* p);
double platform_time(void);

enum {
    LL_KEY_W = 0,
    LL_KEY_A,
    LL_KEY_S,
    LL_KEY_D,
    LL_KEY_SPACE,
    LL_KEY_SHIFT,
    LL_KEY_CTRL,
    LL_KEY_F,
    LL_KEY_G,
    LL_KEY_E,
    LL_KEY_1,
    LL_KEY_2,
    LL_KEY_3,
    LL_KEY_4,
    LL_KEY_5,
    LL_KEY_6,
    LL_KEY_7,
    LL_KEY_8,
    LL_KEY_9,
    LL_KEY_ESCAPE,
    LL_KEY_COUNT
};

enum {
    LL_MOUSE_LEFT = 0,
    LL_MOUSE_RIGHT,
    LL_MOUSE_COUNT
};

#endif
