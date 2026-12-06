#ifndef LL_UTIL_H
#define LL_UTIL_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define LL_PI 3.14159265358979f
#define LL_TAU 6.28318530717958f

#define CHUNK_BX 16
#define CHUNK_BY 256
#define CHUNK_BZ 16
#define SUB_PER_BIG 2
#define WORLD_CX 64
#define WORLD_CZ 64
#define WORLD_SUB_X (WORLD_CX * CHUNK_BX * SUB_PER_BIG)
#define WORLD_SUB_Z (WORLD_CZ * CHUNK_BZ * SUB_PER_BIG)
#define WORLD_SUB_Y (CHUNK_BY * SUB_PER_BIG)
#define SEA_LEVEL 74

static inline int ll_clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float ll_clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float ll_lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float ll_smoothstep(float a, float b, float t) {
    t = ll_clampf((t - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

typedef struct { float x, y, z; } vec3;

static inline vec3 vec3_add(vec3 a, vec3 b) { return (vec3){a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline vec3 vec3_sub(vec3 a, vec3 b) { return (vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline vec3 vec3_scale(vec3 a, float s) { return (vec3){a.x * s, a.y * s, a.z * s}; }
static inline float vec3_dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 vec3_cross(vec3 a, vec3 b) {
    return (vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static inline float vec3_len(vec3 a) { return sqrtf(vec3_dot(a, a)); }
static inline vec3 vec3_norm(vec3 a) {
    float l = vec3_len(a);
    return l > 1e-8f ? vec3_scale(a, 1.0f / l) : (vec3){0, 0, 0};
}

typedef struct { float m[16]; } mat4;

mat4 mat4_identity(void);
mat4 mat4_mul(mat4 a, mat4 b);
mat4 mat4_perspective(float fov_y, float aspect, float znear, float zfar);
mat4 mat4_look_at(vec3 eye, vec3 center, vec3 up);
mat4 mat4_ortho(float l, float r, float b, float t, float n, float f);

#endif
