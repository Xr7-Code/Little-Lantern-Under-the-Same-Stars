#include "platform.h"
#include "../render/gl_loader.h"

#ifdef LL_GLFW_CI_SHIM
#include "glfw3_ci_shim.h"
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

struct Platform {
    GLFWwindow* window;
    float mouse_dx, mouse_dy;
    double last_x, last_y;
    bool cursor_init;
    int wheel_steps;
    bool keys[LL_KEY_COUNT];
    bool keys_prev[LL_KEY_COUNT];
    bool mouse[LL_MOUSE_COUNT];
    bool mouse_prev[LL_MOUSE_COUNT];
    double last_time;
};

static void cursor_cb(GLFWwindow* win, double x, double y) {
    Platform* p = (Platform*)glfwGetWindowUserPointer(win);
    if (!p->cursor_init) {
        p->last_x = x;
        p->last_y = y;
        p->cursor_init = true;
        return;
    }
    p->mouse_dx += (float)(x - p->last_x);
    p->mouse_dy += (float)(y - p->last_y);
    p->last_x = x;
    p->last_y = y;
}

static void scroll_cb(GLFWwindow* win, double xoff, double yoff) {
    Platform* p = (Platform*)glfwGetWindowUserPointer(win);
    (void)xoff;
    p->wheel_steps += (int)yoff;
}

static int map_key(int key) {
    switch (key) {
        case GLFW_KEY_W: return LL_KEY_W;
        case GLFW_KEY_A: return LL_KEY_A;
        case GLFW_KEY_S: return LL_KEY_S;
        case GLFW_KEY_D: return LL_KEY_D;
        case GLFW_KEY_SPACE: return LL_KEY_SPACE;
        case GLFW_KEY_LEFT_SHIFT: return LL_KEY_SHIFT;
        case GLFW_KEY_LEFT_CONTROL: return LL_KEY_CTRL;
        case GLFW_KEY_F: return LL_KEY_F;
        case GLFW_KEY_G: return LL_KEY_G;
        case GLFW_KEY_E: return LL_KEY_E;
        case GLFW_KEY_1: case GLFW_KEY_2: case GLFW_KEY_3: case GLFW_KEY_4: case GLFW_KEY_5:
        case GLFW_KEY_6: case GLFW_KEY_7: case GLFW_KEY_8: case GLFW_KEY_9:
            return LL_KEY_1 + (key - GLFW_KEY_1);
        case GLFW_KEY_ESCAPE: return LL_KEY_ESCAPE;
        default: return -1;
    }
}

static const int k_polled_keys[] = {
    GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_SPACE,
    GLFW_KEY_LEFT_SHIFT, GLFW_KEY_LEFT_CONTROL,
    GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_E,
    GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3, GLFW_KEY_4, GLFW_KEY_5,
    GLFW_KEY_6, GLFW_KEY_7, GLFW_KEY_8, GLFW_KEY_9,
    GLFW_KEY_ESCAPE,
};

Platform* platform_init(int width, int height, const char* title) {
    if (!glfwInit()) return NULL;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    Platform* p = calloc(1, sizeof(Platform));
    p->window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!p->window) {
        free(p);
        glfwTerminate();
        return NULL;
    }
    glfwSetWindowUserPointer(p->window, p);
    glfwSetScrollCallback(p->window, scroll_cb);
    glfwSetCursorPosCallback(p->window, cursor_cb);
    glfwMakeContextCurrent(p->window);
    glfwSetInputMode(p->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
#ifdef GLFW_RAW_MOUSE_MOTION
    glfwSetInputMode(p->window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
#endif
    glfwSwapInterval(1);
    return p;
}

void platform_shutdown(Platform* p) {
    if (!p) return;
    glfwDestroyWindow(p->window);
    glfwTerminate();
    free(p);
}

bool platform_should_close(const Platform* p) {
    return glfwWindowShouldClose(p->window) != 0;
}

void platform_poll_events(Platform* p) {
    memcpy(p->keys_prev, p->keys, sizeof(p->keys));
    memcpy(p->mouse_prev, p->mouse, sizeof(p->mouse));
    p->wheel_steps = 0;
    p->mouse_dx = 0;
    p->mouse_dy = 0;
    glfwPollEvents();

    for (int i = 0; i < LL_KEY_COUNT; i++) p->keys[i] = false;
    for (size_t i = 0; i < sizeof(k_polled_keys) / sizeof(k_polled_keys[0]); i++) {
        if (glfwGetKey(p->window, k_polled_keys[i]) == GLFW_PRESS) {
            int m = map_key(k_polled_keys[i]);
            if (m >= 0) p->keys[m] = true;
        }
    }

    p->mouse[LL_MOUSE_LEFT] = glfwGetMouseButton(p->window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    p->mouse[LL_MOUSE_RIGHT] = glfwGetMouseButton(p->window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
}

void platform_swap_buffers(Platform* p) {
    glfwSwapBuffers(p->window);
}

void* platform_gl_proc(const char* name) {
    return (void*)glfwGetProcAddress(name);
}

void platform_get_mouse_delta(Platform* p, float* dx, float* dy) {
    *dx = p->mouse_dx;
    *dy = p->mouse_dy;
}

void platform_get_framebuffer_size(const Platform* p, int* w, int* h) {
    glfwGetFramebufferSize(p->window, w, h);
}

bool platform_key_down(const Platform* p, int key) {
    return p->keys[key];
}

bool platform_key_pressed(const Platform* p, int key) {
    return p->keys[key] && !p->keys_prev[key];
}

bool platform_mouse_pressed(const Platform* p, int button) {
    return p->mouse[button] && !p->mouse_prev[button];
}

int platform_wheel_steps(Platform* p) {
    return p->wheel_steps;
}

double platform_time(void) {
    return glfwGetTime();
}
