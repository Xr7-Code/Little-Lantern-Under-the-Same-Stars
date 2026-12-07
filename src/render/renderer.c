#include "renderer.h"
#include "gl_loader.h"
#include "atlas.h"
#include "../core/noise.h"
#include "../platform/platform.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>

static const char* k_world_vs =
    "#version 330 core\n"
    "layout(location=0) in vec3 aPos;\n"
    "layout(location=1) in vec2 aUV;\n"
    "layout(location=2) in float aShade;\n"
    "layout(location=3) in float aFace;\n"
    "uniform mat4 uVP;\n"
    "out vec2 vUV;\n"
    "out float vShade;\n"
    "out vec3 vWorld;\n"
    "out float vFace;\n"
    "void main(){ vUV=aUV; vShade=aShade; vWorld=aPos; vFace=aFace; gl_Position=uVP*vec4(aPos,1.0); }";

static const char* k_world_fs =
    "#version 330 core\n"
    "uniform sampler2D uAtlas;\n"
    "uniform float uDayLight;\n"
    "uniform vec3 uFogColor;\n"
    "uniform float uFogDist;\n"
    "uniform vec3 uCamPos;\n"
    "uniform float uCutout;\n"
    "uniform float uWaterAlpha;\n"
    "in vec2 vUV;\n"
    "in float vShade;\n"
    "in vec3 vWorld;\n"
    "in float vFace;\n"
    "uniform float uTime;\n"
    "uniform vec3 uSunDir;\n"
    "uniform float uWaterPass;\n"
    "out vec4 FragColor;\n"
    "vec3 face_normal(float f){\n"
    "  if (f < 0.5) return vec3(1,0,0);\n"
    "  if (f < 1.5) return vec3(-1,0,0);\n"
    "  if (f < 2.5) return vec3(0,1,0);\n"
    "  if (f < 3.5) return vec3(0,-1,0);\n"
    "  if (f < 4.5) return vec3(0,0,1);\n"
    "  return vec3(0,0,-1);\n"
    "}\n"
    "void main(){\n"
    "  vec4 tex = texture(uAtlas, vUV);\n"
    "  if (uCutout > 0.5 && tex.a < 0.5) discard;\n"
    "  vec3 N = face_normal(vFace);\n"
    "  float ndl = max(dot(N, uSunDir), 0.0);\n"
    "  vec3 amb = mix(vec3(0.30,0.35,0.46), vec3(0.52,0.55,0.60), uDayLight);\n"
    "  vec3 sun_col = vec3(1.15,1.05,0.90);\n"
    "  float glow = max(vShade - 1.0, 0.0);\n"
    "  vec3 col = tex.rgb * min(vShade, 1.5);\n"
    "  if (uWaterPass > 0.5) {\n"
    "    vec3 V = normalize(uCamPos - vWorld);\n"
    "    float wave = sin(vWorld.x * 0.9 + uTime * 1.6) * sin(vWorld.z * 0.8 + uTime * 1.1);\n"
    "    vec3 wcol = tex.rgb * (0.80 + 0.20 * wave) * min(vShade, 1.5);\n"
    "    vec3 lit = wcol * (amb + sun_col * max(dot(vec3(0,1,0), uSunDir), 0.0) * uDayLight);\n"
    "    vec3 H = normalize(V + uSunDir);\n"
    "    float nh = max(dot(vec3(0,1,0), H), 0.0);\n"
    "    lit += vec3(1.0,0.97,0.88) * (pow(nh, 140.0) * 1.4 + pow(nh, 8.0) * 0.12) * uDayLight;\n"
    "    float fres = mix(0.55, 0.92, pow(1.0 - max(dot(V, vec3(0,1,0)), 0.0), 2.0));\n"
    "    float dist = length(vWorld - uCamPos);\n"
    "    float fog = clamp(dist / uFogDist, 0.0, 1.0);\n"
    "    lit = mix(lit, uFogColor, fog * fog);\n"
    "    FragColor = vec4(lit, fres * uWaterAlpha);\n"
    "    return;\n"
    "  }\n"
    "  vec3 lit = col * (amb + sun_col * (ndl * uDayLight));\n"
    "  float moon = max(dot(N, -uSunDir), 0.0) * (1.0 - uDayLight);\n"
    "  lit += col * vec3(0.55,0.65,0.95) * moon * 0.22;\n"
    "  lit += tex.rgb * glow * (0.9 + 0.1 * sin(uTime * 9.0));\n"
    "  float dist = length(vWorld - uCamPos);\n"
    "  float fog = clamp(dist / uFogDist, 0.0, 1.0);\n"
    "  fog = fog * fog;\n"
    "  lit = mix(lit, uFogColor, fog);\n"
    "  FragColor = vec4(lit, tex.a * uWaterAlpha);\n"
    "}";

static const char* k_sky_vs =
    "#version 330 core\n"
    "layout(location=0) in vec2 aPos;\n"
    "out vec2 vNDC;\n"
    "void main(){ vNDC = aPos; gl_Position = vec4(aPos, 0.999999, 1.0); }";

static const char* k_sky_fs =
    "#version 330 core\n"
    "uniform vec3 uCamRight;\n"
    "uniform vec3 uCamUp;\n"
    "uniform vec3 uCamFwd;\n"
    "uniform vec2 uTanFov;\n"
    "uniform vec3 uSunDir;\n"
    "uniform float uDayLight;\n"
    "uniform float uWeather;\n"
    "uniform float uTime;\n"
    "in vec2 vNDC;\n"
    "out vec4 FragColor;\n"
    "float hash13(vec3 p){ p = fract(p*0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y)*p.z); }\n"
    "float hash21(vec2 p){ p = fract(p*vec2(123.34,456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }\n"
    "float vnoise(vec2 p){\n"
    "  vec2 i = floor(p);\n"
    "  vec2 f = fract(p);\n"
    "  f = f * f * (3.0 - 2.0 * f);\n"
    "  float a = hash21(i);\n"
    "  float b = hash21(i + vec2(1,0));\n"
    "  float c = hash21(i + vec2(0,1));\n"
    "  float d = hash21(i + vec2(1,1));\n"
    "  return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);\n"
    "}\n"
    "float fbm(vec2 p){\n"
    "  float v = 0.0;\n"
    "  float a = 0.5;\n"
    "  for (int i = 0; i < 4; i++){ v += a * vnoise(p); p = p * 2.1 + vec2(17.3, 9.1); a *= 0.5; }\n"
    "  return v;\n"
    "}\n"
    "void main(){\n"
    "  vec3 dir = normalize(uCamFwd + uCamRight * vNDC.x * uTanFov.x + uCamUp * vNDC.y * uTanFov.y);\n"
    "  vec3 day_zenith = vec3(0.36, 0.58, 0.86);\n"
    "  vec3 day_horizon = vec3(0.78, 0.85, 0.92);\n"
    "  vec3 night_zenith = vec3(0.03, 0.045, 0.09);\n"
    "  vec3 night_horizon = vec3(0.10, 0.12, 0.20);\n"
    "  vec3 zenith = mix(night_zenith, day_zenith, uDayLight);\n"
    "  vec3 horizon = mix(night_horizon, day_horizon, uDayLight);\n"
    "  float t = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);\n"
    "  vec3 col = mix(horizon, zenith, pow(t, 0.7));\n"
    "  float sd = max(dot(dir, uSunDir), 0.0);\n"
    "  col += vec3(1.0, 0.92, 0.75) * (pow(sd, 900.0) * 2.0 + pow(sd, 12.0) * 0.16) * mix(0.15, 1.0, uDayLight);\n"
    "  float sun_disc = smoothstep(0.9986, 0.9991, sd);\n"
    "  col += vec3(1.0, 0.93, 0.70) * sun_disc * mix(0.35, 1.0, uDayLight) * (1.0 - uWeather * 0.85);\n"
    "  float md = max(dot(dir, -uSunDir), 0.0);\n"
    "  float moon_disc = smoothstep(0.9988, 0.9993, md);\n"
    "  float moon_crater = 0.85 + 0.15 * hash13(floor(dir * 160.0));\n"
    "  col += vec3(0.86, 0.89, 0.96) * moon_disc * moon_crater * mix(1.0, 0.18, uDayLight) * (1.0 - uWeather * 0.8);\n"
    "  col += vec3(0.55, 0.60, 0.80) * pow(md, 40.0) * 0.08 * (1.0 - uDayLight);\n"
    "  if (uDayLight < 0.45 && dir.y > 0.02) {\n"
    "    vec3 cell = floor(dir * 90.0);\n"
    "    float s = hash13(cell);\n"
    "    if (s > 0.9965) {\n"
    "      vec3 f = fract(dir * 90.0) - 0.5;\n"
    "      if (max(abs(f.x), max(abs(f.y), abs(f.z))) < 0.17)\n"
    "        col += vec3(0.9, 0.93, 1.0) * (0.70 * (1.0 - uDayLight * 2.0));\n"
    "    }\n"
    "  }\n"
    "  if (dir.y > 0.015) {\n"
    "    vec2 cp = dir.xz / (dir.y + 0.15) * 1.2 + vec2(uTime * 0.006, uTime * 0.002);\n"
    "    float cl = fbm(cp);\n"
    "    float cov = mix(0.62, 0.30, uWeather);\n"
    "    float cm = smoothstep(cov, cov + 0.26, cl);\n"
    "    vec3 cloud_col = mix(vec3(0.97,0.97,1.0), vec3(0.55,0.58,0.65), uWeather) * mix(0.22, 1.0, uDayLight);\n"
    "    col = mix(col, cloud_col, cm * smoothstep(0.015, 0.18, dir.y) * 0.85);\n"
    "  }\n"
    "  col = mix(col, mix(horizon, vec3(0.55,0.58,0.62), 0.5), uWeather * 0.55 * (1.0 - abs(dir.y)));\n"
    "  FragColor = vec4(col, 1.0);\n"
    "}";

static const char* k_hud_vs =
    "#version 330 core\n"
    "layout(location=0) in vec2 aPos;\n"
    "layout(location=1) in vec2 aUV;\n"
    "layout(location=2) in float aShade;\n"
    "uniform mat4 uOrtho;\n"
    "out vec2 vUV;\n"
    "out float vShade;\n"
    "void main(){ vUV = aUV; vShade = aShade; gl_Position = uOrtho * vec4(aPos, 0.0, 1.0); }";

static const char* k_hud_fs =
    "#version 330 core\n"
    "uniform sampler2D uAtlas;\n"
    "in vec2 vUV;\n"
    "in float vShade;\n"
    "out vec4 FragColor;\n"
    "void main(){\n"
    "  vec4 tex = texture(uAtlas, vUV);\n"
    "  if (tex.a < 0.4) discard;\n"
    "  FragColor = vec4(tex.rgb * min(vShade, 1.5), 1.0);\n"
    "}";

#define k_vignette_vs k_sky_vs

static const char* k_vignette_fs =
    "#version 330 core\n"
    "uniform float uColdness;\n"
    "uniform float uUnderwater;\n"
    "in vec2 vNDC;\n"
    "out vec4 FragColor;\n"
    "void main(){\n"
    "  float r = length(vNDC * vec2(1.0, 0.85));\n"
    "  float dark = smoothstep(0.45, 1.55, r) * 0.52;\n"
    "  float frost = smoothstep(0.40, 1.45, r) * uColdness * 0.72;\n"
    "  float a = max(dark, frost);\n"
    "  vec3 col = a > 0.001 ? vec3(0.82, 0.89, 0.99) * (frost / (dark + frost)) : vec3(0.0);\n"
    "  float uw = smoothstep(0.25, 1.35, r) * uUnderwater;\n"
    "  col = mix(col, vec3(0.04, 0.16, 0.26), uw);\n"
    "  FragColor = vec4(col, clamp(max(a, uw * 0.45), 0.0, 1.0));\n"
    "}";

typedef struct {
    GLuint vao, vbo, ebo;
    int index_count;
} GLBuf;

typedef struct {
    GLBuf opaque, cutout, water;
    bool valid;
} ChunkGL;

#define PARTICLE_COUNT 360

typedef struct {
    vec3 pos;
    float speed;
    float sway;
    float phase;
} Particle;

struct Renderer {
    GLuint world_prog, sky_prog, hud_prog, vig_prog;
    GLint world_uVP, world_uDayLight, world_uFogColor, world_uFogDist, world_uCamPos, world_uCutout, world_uWaterAlpha;
    GLint world_uTime, world_uSunDir, world_uWaterPass;
    GLint sky_uRight, sky_uUp, sky_uFwd, sky_uTanFov, sky_uSunDir, sky_uDayLight, sky_uWeather, sky_uTime;
    GLint hud_uOrtho;
    GLint vig_uColdness, vig_uUnderwater;
    GLuint atlas_tex;
    GLBuf sky_buf, vig_buf, ent_buf, hud_buf, line_buf;
    ChunkGL* chunks[WORLD_CX][WORLD_CZ];
    ChunkMesh cscratch;
    MeshBuffer escratch;
    Particle particles[PARTICLE_COUNT];
    bool particles_init;
    uint32_t particle_tick;
    double prev_time;
};

static void print_shader_log(GLuint sh, const char* name) {
    char log[2048];
    GLsizei len = 0;
    log[0] = '\0';
    llglGetShaderInfoLog(sh, (GLsizei)sizeof(log), &len, log);
    fprintf(stderr, "Shader-Fehler (%s):\n%s\n", name, len > 0 ? log : "keine Details");
}

static GLint build_program(const char* vs, const char* fs, const char* name) {
    GLint vs_s = llglCreateShader(GL_VERTEX_SHADER);
    llglShaderSource(vs_s, 1, &vs, NULL);
    llglCompileShader(vs_s);
    GLint ok = 0;
    llglGetShaderiv(vs_s, GL_COMPILE_STATUS, &ok);
    if (!ok) { print_shader_log(vs_s, name); return 0; }
    GLint fs_s = llglCreateShader(GL_FRAGMENT_SHADER);
    llglShaderSource(fs_s, 1, &fs, NULL);
    llglCompileShader(fs_s);
    llglGetShaderiv(fs_s, GL_COMPILE_STATUS, &ok);
    if (!ok) { print_shader_log(fs_s, name); llglDeleteShader(vs_s); return 0; }
    GLuint prog = llglCreateProgram();
    llglAttachShader(prog, vs_s);
    llglAttachShader(prog, fs_s);
    llglLinkProgram(prog);
    llglGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GLsizei len = 0;
        log[0] = '\0';
        llglGetProgramInfoLog(prog, (GLsizei)sizeof(log), &len, log);
        fprintf(stderr, "Link-Fehler (%s):\n%s\n", name, len > 0 ? log : "keine Details");
    }
    llglDeleteShader(vs_s);
    llglDeleteShader(fs_s);
    if (!ok) return 0;
    return (GLint)prog;
}

static void buf_create(GLBuf* b) {
    llglGenVertexArrays(1, &b->vao);
    llglGenBuffers(1, &b->vbo);
    llglGenBuffers(1, &b->ebo);
    b->index_count = 0;
}

static void buf_destroy(GLBuf* b) {
    if (b->vao) llglDeleteVertexArrays(1, &b->vao);
    if (b->vbo) llglDeleteBuffers(1, &b->vbo);
    if (b->ebo) llglDeleteBuffers(1, &b->ebo);
    b->vao = b->vbo = b->ebo = 0;
}

static void buf_upload(GLBuf* b, const MeshBuffer* mb) {
    if (mb->index_count == 0) {
        b->index_count = 0;
        return;
    }
    llglBindVertexArray(b->vao);
    llglBindBuffer(GL_ARRAY_BUFFER, b->vbo);
    llglBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * 7 * (size_t)mb->vertex_count), mb->vertices, GL_DYNAMIC_DRAW);
    llglBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b->ebo);
    llglBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(sizeof(uint32_t) * (size_t)mb->index_count), mb->indices, GL_DYNAMIC_DRAW);
    llglEnableVertexAttribArray(0);
    llglVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 28, (void*)0);
    llglEnableVertexAttribArray(1);
    llglVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 28, (void*)(3 * sizeof(float)));
    llglEnableVertexAttribArray(2);
    llglVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 28, (void*)(5 * sizeof(float)));
    llglEnableVertexAttribArray(3);
    llglVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 28, (void*)(6 * sizeof(float)));
    llglBindVertexArray(0);
    b->index_count = mb->index_count;
}

Renderer* renderer_create(void) {
    Renderer* r = calloc(1, sizeof(Renderer));
    r->world_prog = (GLuint)build_program(k_world_vs, k_world_fs, "world");
    r->sky_prog = (GLuint)build_program(k_sky_vs, k_sky_fs, "sky");
    r->hud_prog = (GLuint)build_program(k_hud_vs, k_hud_fs, "hud");
    r->vig_prog = (GLuint)build_program(k_vignette_vs, k_vignette_fs, "vignette");
    if (!r->world_prog || !r->sky_prog || !r->hud_prog || !r->vig_prog) {
        free(r);
        return NULL;
    }
    r->world_uVP = llglGetUniformLocation(r->world_prog, "uVP");
    r->world_uDayLight = llglGetUniformLocation(r->world_prog, "uDayLight");
    r->world_uFogColor = llglGetUniformLocation(r->world_prog, "uFogColor");
    r->world_uFogDist = llglGetUniformLocation(r->world_prog, "uFogDist");
    r->world_uCamPos = llglGetUniformLocation(r->world_prog, "uCamPos");
    r->world_uCutout = llglGetUniformLocation(r->world_prog, "uCutout");
    r->world_uWaterAlpha = llglGetUniformLocation(r->world_prog, "uWaterAlpha");
    r->world_uTime = llglGetUniformLocation(r->world_prog, "uTime");
    r->world_uSunDir = llglGetUniformLocation(r->world_prog, "uSunDir");
    r->world_uWaterPass = llglGetUniformLocation(r->world_prog, "uWaterPass");
    r->sky_uRight = llglGetUniformLocation(r->sky_prog, "uCamRight");
    r->sky_uUp = llglGetUniformLocation(r->sky_prog, "uCamUp");
    r->sky_uFwd = llglGetUniformLocation(r->sky_prog, "uCamFwd");
    r->sky_uTanFov = llglGetUniformLocation(r->sky_prog, "uTanFov");
    r->sky_uSunDir = llglGetUniformLocation(r->sky_prog, "uSunDir");
    r->sky_uDayLight = llglGetUniformLocation(r->sky_prog, "uDayLight");
    r->sky_uWeather = llglGetUniformLocation(r->sky_prog, "uWeather");
    r->sky_uTime = llglGetUniformLocation(r->sky_prog, "uTime");
    r->hud_uOrtho = llglGetUniformLocation(r->hud_prog, "uOrtho");
    r->vig_uColdness = llglGetUniformLocation(r->vig_prog, "uColdness");
    r->vig_uUnderwater = llglGetUniformLocation(r->vig_prog, "uUnderwater");

    uint32_t* px = atlas_generate();
    llglGenTextures(1, &r->atlas_tex);
    llglBindTexture(GL_TEXTURE_2D, r->atlas_tex);
    llglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    llglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ATLAS_SIZE_PX, ATLAS_SIZE_PX, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    llglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    llglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    llglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    llglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    free(px);

    buf_create(&r->sky_buf);
    buf_create(&r->vig_buf);
    buf_create(&r->ent_buf);
    buf_create(&r->hud_buf);
    buf_create(&r->line_buf);
    mesh_buffer_init(&r->cscratch.opaque);
    mesh_buffer_init(&r->cscratch.cutout);
    mesh_buffer_init(&r->cscratch.water);
    mesh_buffer_init(&r->escratch);

    const float tri[6] = {-1, -1, 3, -1, -1, 3};
    MeshBuffer tmp;
    mesh_buffer_init(&tmp);
    tmp.vertices = malloc(sizeof(float) * 7 * 3);
    float* v = tmp.vertices;
    for (int i = 0; i < 3; i++) {
        v[i * 7 + 0] = tri[i * 2 + 0];
        v[i * 7 + 1] = tri[i * 2 + 1];
        v[i * 7 + 3] = (tri[i * 2 + 0] + 1.0f) * 0.5f;
        v[i * 7 + 4] = (tri[i * 2 + 1] + 1.0f) * 0.5f;
        v[i * 7 + 5] = 1.0f;
        v[i * 7 + 6] = 2.0f;
    }
    tmp.vertex_count = 3;
    tmp.indices = malloc(sizeof(uint32_t) * 3);
    tmp.indices[0] = 0;
    tmp.indices[1] = 1;
    tmp.indices[2] = 2;
    tmp.index_count = 3;
    buf_upload(&r->sky_buf, &tmp);
    buf_upload(&r->vig_buf, &tmp);
    mesh_buffer_free(&tmp);

    llglEnable(GL_DEPTH_TEST);
    llglDepthFunc(GL_LEQUAL);
    llglEnable(GL_CULL_FACE);
    llglCullFace(GL_BACK);
    return r;
}

void renderer_destroy(Renderer* r) {
    if (!r) return;
    for (int cx = 0; cx < WORLD_CX; cx++)
        for (int cz = 0; cz < WORLD_CZ; cz++)
            if (r->chunks[cx][cz]) {
                buf_destroy(&r->chunks[cx][cz]->opaque);
                buf_destroy(&r->chunks[cx][cz]->cutout);
                buf_destroy(&r->chunks[cx][cz]->water);
                free(r->chunks[cx][cz]);
            }
    buf_destroy(&r->sky_buf);
    buf_destroy(&r->vig_buf);
    buf_destroy(&r->ent_buf);
    buf_destroy(&r->hud_buf);
    buf_destroy(&r->line_buf);
    mesh_buffer_free(&r->escratch);
    free(r);
}

static void push_box(MeshBuffer* mb, vec3 center, float hx, float hy, float hz, float yaw, int tile, float shade) {
    float ca = cosf(yaw), sa = sinf(yaw);
    static const int corners[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1},
                                      {-1, 1, -1},  {1, 1, -1},  {1, 1, 1},  {-1, 1, 1}};
    static const int faces[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {3, 2, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {0, 3, 7, 4}};
    static const float fshade[6] = {0.78f, 0.78f, 1.0f, 0.5f, 0.88f, 0.88f};
    static const int face_id[6] = {3, 2, 4, 5, 0, 1};
    for (int f = 0; f < 6; f++) {
        float p[4][3];
        float uv[4][2];
        uv_rect(tile, 0, 0, 1, 1, uv);
        for (int i = 0; i < 4; i++) {
            int c = faces[f][i];
            float lx = (float)corners[c][0] * hx;
            float ly = (float)corners[c][1] * hy;
            float lz = (float)corners[c][2] * hz;
            float wx = lx * ca + lz * sa;
            float wz = -lx * sa + lz * ca;
            p[i][0] = center.x + wx;
            p[i][1] = center.y + ly;
            p[i][2] = center.z + wz;
        }
        emit_quad(mb, p, uv, fshade[f] * shade, face_id[f]);
    }
}

static void update_particles(Renderer* r, GameState* g, float dt) {
    PlayerState* p = &g->player;
    bool snow = g->weather.type == WEATHER_SNOWFALL;
    bool rain = g->weather.type == WEATHER_RAIN;
    r->particle_tick += 1;
    if (!r->particles_init) {
        for (int i = 0; i < PARTICLE_COUNT; i++) {
            Particle* pt = &r->particles[i];
            pt->pos.x = p->pos.x + (float)(noise_hash2(0x9A11u, i, 1) % 64) - 32.0f;
            pt->pos.y = p->pos.y + 6.0f + (float)(noise_hash2(0x9A11u, i, 2) % 20);
            pt->pos.z = p->pos.z + (float)(noise_hash2(0x9A11u, i, 3) % 64) - 32.0f;
            pt->speed = snow ? 2.0f + (float)(noise_hash2(0x9A11u, i, 4) % 10) / 10.0f
                             : 12.0f + (float)(noise_hash2(0x9A11u, i, 4) % 40) / 10.0f;
            pt->sway = (float)(noise_hash2(0x9A11u, i, 5) % 100) / 100.0f;
            pt->phase = (float)(noise_hash2(0x9A11u, i, 6) % 628) / 100.0f;
        }
        r->particles_init = true;
    }
    if (!snow && !rain) return;
    for (int i = 0; i < PARTICLE_COUNT; i++) {
        Particle* pt = &r->particles[i];
        pt->phase += dt * (snow ? 1.4f : 0.6f);
        pt->pos.y -= pt->speed * dt;
        if (snow) {
            pt->pos.x += sinf(pt->phase + pt->sway * 6.28f) * dt * 0.8f + g->weather.wind * dt * 1.5f;
            pt->pos.z += cosf(pt->phase * 0.7f) * dt * 0.5f;
        } else {
            pt->pos.x += g->weather.wind * dt * 3.0f;
        }
        float dx = pt->pos.x - p->pos.x, dz = pt->pos.z - p->pos.z;
        if (pt->pos.y < p->pos.y - 8.0f || dx * dx + dz * dz > 42.0f * 42.0f) {
            pt->pos.x = p->pos.x + (float)(noise_hash2(0x9A22u, r->particle_tick, i * 3 + 1) % 64) - 32.0f;
            pt->pos.y = p->pos.y + 14.0f + (float)(noise_hash2(0x9A22u, r->particle_tick, i * 3 + 2) % 14);
            pt->pos.z = p->pos.z + (float)(noise_hash2(0x9A22u, r->particle_tick, i * 3 + 3) % 64) - 32.0f;
        }
    }
}

static void build_entities(Renderer* r, GameState* g) {
    MeshBuffer* mb = &r->escratch;
    mesh_buffer_reset(mb);

    FoxCompanion* f = &g->fox;
    float wag = sinf(f->tail_wag) * 0.25f;
    float body_h = f->curled ? 0.45f : 0.55f;
    float ear = 1.0f - f->ear_drop;
    vec3 fwd = {-sinf(f->yaw), 0.0f, cosf(f->yaw)};
    vec3 rgtd = {-cosf(f->yaw), 0.0f, -sinf(f->yaw)};

    if (f->curled) {
        vec3 c = vec3_add(f->pos, (vec3){0, body_h, 0});
        push_box(mb, c, 0.42f, body_h, 0.42f, f->yaw, TILE_FOX_ORANGE, 1.0f);
        push_box(mb, vec3_add(f->pos, (vec3){fwd.x * 0.18f, body_h * 0.8f, fwd.z * 0.18f}),
                 0.28f, body_h * 0.55f, 0.30f, f->yaw, TILE_FOX_CREAM, 1.0f);
        vec3 tail = vec3_add(f->pos, (vec3){-fwd.x * 0.42f, body_h * 0.7f, -fwd.z * 0.42f});
        push_box(mb, tail, 0.30f, 0.16f, 0.22f, f->yaw, TILE_FOX_CREAM, 1.0f);
    } else {
        vec3 body = vec3_add(f->pos, (vec3){0, body_h, 0});
        push_box(mb, body, 0.32f, body_h, 0.58f, f->yaw, TILE_FOX_ORANGE, 1.0f);
        push_box(mb, vec3_add(f->pos, (vec3){0, body_h * 0.55f, 0}), 0.26f, body_h * 0.5f, 0.50f, f->yaw,
                 TILE_FOX_CREAM, 1.0f);
        vec3 head = vec3_add(f->pos, (vec3){fwd.x * 0.66f, body_h + 0.16f, fwd.z * 0.66f});
        push_box(mb, head, 0.22f, 0.20f, 0.22f, f->yaw, TILE_FOX_ORANGE, 1.05f);
        push_box(mb, vec3_add(head, (vec3){fwd.x * 0.20f, -0.04f, fwd.z * 0.20f}), 0.10f, 0.09f, 0.12f, f->yaw,
                 TILE_FOX_CREAM, 1.05f);
        vec3 ear_l = vec3_add(head, (vec3){rgtd.x * -0.11f + fwd.x * 0.06f, 0.24f, rgtd.z * -0.11f + fwd.z * 0.06f});
        vec3 ear_r = vec3_add(head, (vec3){rgtd.x * 0.11f + fwd.x * 0.06f, 0.24f, rgtd.z * 0.11f + fwd.z * 0.06f});
        push_box(mb, ear_l, 0.06f, 0.13f * ear, 0.05f, f->yaw, TILE_FOX_DARK, 1.0f);
        push_box(mb, ear_r, 0.06f, 0.13f * ear, 0.05f, f->yaw, TILE_FOX_DARK, 1.0f);
        float step = sinf(f->tail_wag * 1.3f) * 0.10f;
        vec3 legs[4];
        legs[0] = vec3_add(f->pos, (vec3){rgtd.x * -0.20f - fwd.x * 0.30f + fwd.x * step, 0.18f,
                                          rgtd.z * -0.20f - fwd.z * 0.30f + fwd.z * step});
        legs[1] = vec3_add(f->pos, (vec3){rgtd.x * 0.20f - fwd.x * 0.30f - fwd.x * step, 0.18f,
                                          rgtd.z * 0.20f - fwd.z * 0.30f - fwd.z * step});
        legs[2] = vec3_add(f->pos, (vec3){rgtd.x * -0.20f + fwd.x * 0.30f - fwd.x * step, 0.18f,
                                          rgtd.z * -0.20f + fwd.z * 0.30f - fwd.z * step});
        legs[3] = vec3_add(f->pos, (vec3){rgtd.x * 0.20f + fwd.x * 0.30f + fwd.x * step, 0.18f,
                                          rgtd.z * 0.20f + fwd.z * 0.30f + fwd.z * step});
        for (int i = 0; i < 4; i++) push_box(mb, legs[i], 0.08f, 0.20f, 0.08f, f->yaw, TILE_FOX_ORANGE, 0.85f);
        vec3 tail = vec3_add(f->pos, (vec3){-fwd.x * 0.72f + rgtd.x * wag * 0.18f, body_h + 0.16f,
                                            -fwd.z * 0.72f + rgtd.z * wag * 0.18f});
        push_box(mb, tail, 0.13f, 0.13f, 0.36f, f->yaw + wag * 0.4f, TILE_FOX_CREAM, 1.0f);
    }

    for (int i = 0; i < g->creature_count; i++) {
        Creature* cr = &g->creatures[i];
        float fwd_x = -sinf(cr->yaw), fwd_z = cosf(cr->yaw);
        float rgt_x = -cosf(cr->yaw), rgt_z = -sinf(cr->yaw);
        float swing = cr->moving ? sinf(cr->phase) * 0.14f : 0.0f;
        if (cr->type == CREATURE_RABBIT) {
            float hop = cr->moving ? fabsf(sinf(cr->phase)) * 0.22f : 0.0f;
            vec3 base = vec3_add(cr->pos, (vec3){0, hop, 0});
            push_box(mb, vec3_add(base, (vec3){0, 0.22f, 0}), 0.20f, 0.18f, 0.26f, cr->yaw, TILE_FOX_CREAM, 1.0f);
            vec3 head = vec3_add(base, (vec3){fwd_x * 0.26f, 0.38f, fwd_z * 0.26f});
            push_box(mb, head, 0.15f, 0.14f, 0.15f, cr->yaw, TILE_FOX_CREAM, 1.05f);
            push_box(mb, vec3_add(head, (vec3){rgt_x * -0.06f + fwd_x * 0.03f, 0.22f, rgt_z * -0.06f + fwd_z * 0.03f}),
                     0.04f, 0.16f, 0.04f, cr->yaw, TILE_FOX_CREAM, 1.0f);
            push_box(mb, vec3_add(head, (vec3){rgt_x * 0.06f + fwd_x * 0.03f, 0.22f, rgt_z * 0.06f + fwd_z * 0.03f}),
                     0.04f, 0.16f, 0.04f, cr->yaw, TILE_FOX_CREAM, 1.0f);
            push_box(mb, vec3_add(base, (vec3){-fwd_x * 0.24f, 0.34f + hop * 0.3f, -fwd_z * 0.24f}),
                     0.09f, 0.09f, 0.09f, cr->yaw, TILE_WHITE, 1.0f);
        } else if (cr->type == CREATURE_SHEEP) {
            vec3 base = cr->pos;
            push_box(mb, vec3_add(base, (vec3){0, 0.58f, 0}), 0.42f, 0.30f, 0.56f, cr->yaw, TILE_WHITE, 1.0f);
            vec3 head = vec3_add(base, (vec3){fwd_x * 0.62f, 0.78f, fwd_z * 0.62f});
            push_box(mb, head, 0.15f, 0.16f, 0.15f, cr->yaw, TILE_FOX_DARK, 1.0f);
            for (int l = 0; l < 4; l++) {
                float sgn_x = (l % 2 == 0) ? -0.20f : 0.20f;
                float sgn_z = (l < 2) ? -0.32f : 0.32f;
                float ls = (l < 2) ? swing : -swing;
                push_box(mb, vec3_add(base, (vec3){rgt_x * sgn_x + fwd_x * (sgn_z + ls), 0.16f,
                                                   rgt_z * sgn_x + fwd_z * (sgn_z + ls)}),
                         0.09f, 0.18f, 0.09f, cr->yaw, TILE_FOX_DARK, 0.9f);
            }
        } else if (cr->type == CREATURE_DEER) {
            vec3 base = cr->pos;
            push_box(mb, vec3_add(base, (vec3){0, 1.05f, 0}), 0.30f, 0.32f, 0.62f, cr->yaw, TILE_FOX_ORANGE, 1.0f);
            push_box(mb, vec3_add(base, (vec3){0, 0.80f, 0}), 0.26f, 0.14f, 0.55f, cr->yaw, TILE_FOX_CREAM, 1.0f);
            vec3 neck = vec3_add(base, (vec3){fwd_x * 0.52f, 1.48f, fwd_z * 0.52f});
            push_box(mb, neck, 0.13f, 0.26f, 0.13f, cr->yaw, TILE_FOX_ORANGE, 1.0f);
            vec3 head = vec3_add(base, (vec3){fwd_x * 0.64f, 1.78f, fwd_z * 0.64f});
            push_box(mb, head, 0.14f, 0.13f, 0.20f, cr->yaw, TILE_FOX_ORANGE, 1.05f);
            push_box(mb, vec3_add(head, (vec3){rgt_x * -0.10f, 0.24f, 0}), 0.03f, 0.20f, 0.03f, cr->yaw,
                     TILE_GUARDIAN_BONE, 1.0f);
            push_box(mb, vec3_add(head, (vec3){rgt_x * 0.10f, 0.24f, 0}), 0.03f, 0.20f, 0.03f, cr->yaw,
                     TILE_GUARDIAN_BONE, 1.0f);
            for (int l = 0; l < 4; l++) {
                float sgn_x = (l % 2 == 0) ? -0.20f : 0.20f;
                float sgn_z = (l < 2) ? -0.40f : 0.40f;
                float ls = (l < 2) ? swing : -swing;
                push_box(mb, vec3_add(base, (vec3){rgt_x * sgn_x + fwd_x * (sgn_z + ls), 0.50f,
                                                   rgt_z * sgn_x + fwd_z * (sgn_z + ls)}),
                         0.09f, 0.48f, 0.09f, cr->yaw, TILE_FOX_ORANGE, 0.9f);
            }
        } else {
            float flap = sinf(cr->phase * 2.5f) * 0.10f;
            vec3 base = cr->pos;
            push_box(mb, vec3_add(base, (vec3){0, 0.10f, 0}), 0.10f, 0.09f, 0.16f, cr->yaw, TILE_FOX_DARK, 1.0f);
            push_box(mb, vec3_add(base, (vec3){rgt_x * -0.16f, 0.12f + flap, rgt_z * -0.16f}),
                     0.20f, 0.02f, 0.10f, cr->yaw, TILE_FOX_ORANGE, 1.0f);
            push_box(mb, vec3_add(base, (vec3){rgt_x * 0.16f, 0.12f + flap, rgt_z * 0.16f}),
                     0.20f, 0.02f, 0.10f, cr->yaw, TILE_FOX_ORANGE, 1.0f);
        }
    }

    bool snow_now = g->weather.type == WEATHER_SNOWFALL;
    bool rain_now = g->weather.type == WEATHER_RAIN;
    if (snow_now || rain_now) {
        for (int i = 0; i < PARTICLE_COUNT; i++) {
            Particle* pt = &r->particles[i];
            if (snow_now)
                push_box(mb, pt->pos, 0.06f, 0.06f, 0.06f, 0.0f, TILE_ICE, 1.12f);
            else
                push_box(mb, pt->pos, 0.03f, 0.26f, 0.03f, 0.0f, TILE_WHITE, 0.85f);
        }
    }

    for (int i = 0; i < g->guardian_count; i++) {
        ForestGuardian* gd = &g->guardians[i];
        vec3 base = gd->pos;
        vec3 gfw = {-sinf(gd->yaw), 0.0f, cosf(gd->yaw)};
        vec3 grt = {-cosf(gd->yaw), 0.0f, -sinf(gd->yaw)};
        push_box(mb, vec3_add(base, (vec3){0, 1.6f, 0}), 0.7f, 1.3f, 0.45f, gd->yaw, TILE_GUARDIAN_WOOD, 1.0f);
        push_box(mb, vec3_add(base, (vec3){0, 2.55f, 0}), 0.6f, 0.25f, 0.4f, gd->yaw, TILE_GUARDIAN_MOSS, 1.0f);
        push_box(mb, vec3_add(base, (vec3){grt.x * -0.78f, 1.7f, grt.z * -0.78f}), 0.12f, 0.9f, 0.12f, gd->yaw,
                 TILE_GUARDIAN_WOOD, 0.9f);
        push_box(mb, vec3_add(base, (vec3){grt.x * 0.78f, 1.7f, grt.z * 0.78f}), 0.12f, 0.9f, 0.12f, gd->yaw,
                 TILE_GUARDIAN_WOOD, 0.9f);
        push_box(mb, vec3_add(base, (vec3){grt.x * -0.34f, 0.35f, grt.z * -0.34f}), 0.16f, 0.4f, 0.16f, gd->yaw,
                 TILE_GUARDIAN_MOSS, 0.9f);
        push_box(mb, vec3_add(base, (vec3){grt.x * 0.34f, 0.35f, grt.z * 0.34f}), 0.16f, 0.4f, 0.16f, gd->yaw,
                 TILE_GUARDIAN_MOSS, 0.9f);
        vec3 head = vec3_add(base, (vec3){gfw.x * 0.25f, 3.35f, gfw.z * 0.25f});
        push_box(mb, head, 0.3f, 0.3f, 0.28f, gd->yaw, TILE_GUARDIAN_BONE, 1.05f);
        float glow = 0.8f + 0.6f * gd->agitation;
        vec3 eye_l = vec3_add(head, (vec3){grt.x * -0.14f + gfw.x * 0.24f, 0.05f, grt.z * -0.14f + gfw.z * 0.24f});
        vec3 eye_r = vec3_add(head, (vec3){grt.x * 0.14f + gfw.x * 0.24f, 0.05f, grt.z * 0.14f + gfw.z * 0.24f});
        push_box(mb, eye_l, 0.05f, 0.05f, 0.05f, gd->yaw, TILE_GUARDIAN_GLOW, glow + 1.0f);
        push_box(mb, eye_r, 0.05f, 0.05f, 0.05f, gd->yaw, TILE_GUARDIAN_GLOW, glow + 1.0f);
        vec3 antler_l0 = vec3_add(head, (vec3){grt.x * -0.22f + gfw.x * 0.10f, 0.42f, grt.z * -0.22f + gfw.z * 0.10f});
        vec3 antler_r0 = vec3_add(head, (vec3){grt.x * 0.22f + gfw.x * 0.10f, 0.42f, grt.z * 0.22f + gfw.z * 0.10f});
        push_box(mb, antler_l0, 0.04f, 0.34f, 0.04f, gd->yaw, TILE_GUARDIAN_BONE, 1.0f);
        push_box(mb, antler_r0, 0.04f, 0.34f, 0.04f, gd->yaw, TILE_GUARDIAN_BONE, 1.0f);
        vec3 antler_l1 = vec3_add(antler_l0, (vec3){grt.x * -0.14f + gfw.x * 0.08f, 0.30f, grt.z * -0.14f + gfw.z * 0.08f});
        vec3 antler_r1 = vec3_add(antler_r0, (vec3){grt.x * 0.14f + gfw.x * 0.08f, 0.30f, grt.z * 0.14f + gfw.z * 0.08f});
        push_box(mb, antler_l1, 0.03f, 0.20f, 0.03f, gd->yaw, TILE_GUARDIAN_BONE, 1.0f);
        push_box(mb, antler_r1, 0.03f, 0.20f, 0.03f, gd->yaw, TILE_GUARDIAN_BONE, 1.0f);
    }
}

static void hud_quad(MeshBuffer* mb, float x, float y, float w, float h, int tile, float shade) {
    float uv[4][2];
    uv_rect(tile, 0, 0, 1, 1, uv);
    float p[4][3] = {{x, y, 0}, {x + w, y, 0}, {x + w, y + h, 0}, {x, y + h, 0}};
    emit_quad(mb, p, uv, shade, 2);
}

static void hud_text(MeshBuffer* mb, const char* text, float x, float y, float scale, float shade) {
    for (int c = 0; text[c] && c < 160; c++) {
        int t = font_glyph_tile(text[c]);
        if (t >= 0) hud_quad(mb, x + (float)c * 8.0f * scale, y, 8.0f * scale, 11.0f * scale, t, shade);
    }
}

static void build_hud(Renderer* r, GameState* g, int width, int height) {
    MeshBuffer* mb = &r->escratch;
    mesh_buffer_reset(mb);
    float scale = (float)height / 720.0f;
    PlayerState* p = &g->player;

    for (int i = 0; i < INVENTORY_SLOTS; i++) {
        float x = (float)width * 0.5f - 4.5f * 44.0f * scale + (float)i * 44.0f * scale;
        float y = 16.0f * scale;
        hud_quad(mb, x, y, 40.0f * scale, 40.0f * scale, TILE_FOX_DARK, 0.9f);
        Material m = inventory_selected(&g->inventory, i);
        if (m != MAT_AIR && g->inventory.slots[i].count > 0) {
            hud_quad(mb, x + 4.0f * scale, y + 4.0f * scale, 32.0f * scale, 32.0f * scale,
                     g_blocks[m].tile_side, 1.0f);
            char buf[16];
            snprintf(buf, sizeof(buf), "%d", g->inventory.slots[i].count);
            for (int c = 0; buf[c]; c++) {
                int t = font_glyph_tile(buf[c]);
                if (t >= 0) hud_quad(mb, x + 4.0f * scale + (float)c * 6.0f * scale, y + 28.0f * scale, 6.0f * scale, 8.0f * scale, t, 1.2f);
            }
        }
        if (i == g->player.selected) hud_quad(mb, x - 2.0f * scale, y - 2.0f * scale, 44.0f * scale, 44.0f * scale, TILE_WHITE, 0.25f);
    }

    const char* sel_name = "LEER";
    Material sel = inventory_selected(&g->inventory, g->player.selected);
    if (sel != MAT_AIR && g->inventory.slots[g->player.selected].count > 0) sel_name = g_blocks[sel].name;
    char sel_upper[24];
    for (int c = 0; sel_name[c] && c < 23; c++) sel_upper[c] = (char)toupper((unsigned char)sel_name[c]);
    sel_upper[strlen(sel_name) < 23 ? strlen(sel_name) : 23] = 0;
    hud_text(mb, sel_upper, (float)width * 0.5f - 4.5f * 44.0f * scale, 58.0f * scale, scale, 1.15f);

    float cx = (float)width * 0.5f, cy = (float)height * 0.5f;
    float cs = 7.0f * scale;
    hud_quad(mb, cx - cs - 1.0f * scale, cy - 1.5f * scale, 2.0f * (cs + 1.0f * scale), 3.0f * scale, TILE_FOX_DARK, 0.55f);
    hud_quad(mb, cx - 1.5f * scale, cy - cs - 1.0f * scale, 3.0f * scale, 2.0f * (cs + 1.0f * scale), TILE_FOX_DARK, 0.55f);
    hud_quad(mb, cx - cs, cy - 1.0f * scale, 2.0f * cs, 2.0f * scale, TILE_WHITE, 0.42f);
    hud_quad(mb, cx - 1.0f * scale, cy - cs, 2.0f * scale, 2.0f * cs, TILE_WHITE, 0.42f);

    if (p->coldness > 0.02f) {
        float bx = 12.0f, by = (float)height - 74.0f * scale;
        float bw = 130.0f * scale, bh = 8.0f * scale;
        hud_quad(mb, bx - 1.0f, by - 1.0f, bw + 2.0f, bh + 2.0f, TILE_FOX_DARK, 0.55f);
        hud_quad(mb, bx, by, bw * ll_clampf(p->coldness, 0.0f, 1.0f), bh, TILE_ICE, 1.05f);
        hud_text(mb, "KAELTE", bx, by - 13.0f * scale, scale * 0.75f, 0.9f);
    }

    char line[160];
    int hours = (int)(g->time_of_day * 24.0f);
    int mins = (int)((g->time_of_day * 24.0f - (float)hours) * 60.0f);
    const char* wname = g->weather.type == WEATHER_CLEAR     ? "KLAR"
                        : g->weather.type == WEATHER_OVERCAST ? "BEDECKT"
                        : g->weather.type == WEATHER_RAIN     ? "REGEN"
                                                             : "SCHNEEFALL";
    snprintf(line, sizeof(line), "LITTLE LANTERN - UNDER THE SAME STARS");
    hud_text(mb, line, 12.0f, (float)height - 30.0f * scale, scale, 1.1f);
    snprintf(line, sizeof(line), "MODUS %s   ZEIT %02d:%02d   WETTER %s   MAUSRAD: MODUS   F: FUCHS FUETTERN",
             g->player.build_1x1x1 ? "1X1X1" : "2X2X2", hours, mins, wname);
    hud_text(mb, line, 12.0f, (float)height - 44.0f * scale, scale, 1.0f);
    if (g->hint_timer > 0 && g->hint[0]) {
        hud_text(mb, g->hint, 12.0f, (float)height - 58.0f * scale, scale, 1.2f);
    }
    (void)width;
}

void renderer_render(Renderer* r, GameState* g, int width, int height) {
    llglViewport(0, 0, width, height);
    PlayerState* p = &g->player;
    vec3 eye = game_player_eye(g);
    double now = platform_time();
    float dt = (float)(now - r->prev_time);
    r->prev_time = now;
    if (dt < 0.0f || dt > 0.1f) dt = 0.016f;
    update_particles(r, g, dt);
    float day = ll_clampf(sinf(g->time_of_day * LL_PI * 2.0f - LL_PI * 0.5f) * 1.6f + 0.5f, 0.0f, 1.0f);
    float weather = g->weather.type == WEATHER_CLEAR ? 0.0f : (g->weather.type == WEATHER_OVERCAST ? 0.4f : 1.0f);
    vec3 sun = (vec3){sinf(g->time_of_day * LL_TAU), -cosf(g->time_of_day * LL_TAU), 0.25f};
    sun = vec3_norm(sun);
    vec3 fog_day = {0.72f, 0.80f, 0.88f};
    vec3 fog_night = {0.05f, 0.06f, 0.10f};
    vec3 fog = vec3_scale(vec3_add(vec3_scale(fog_night, 1.0f - day), vec3_scale(fog_day, day)), 1.0f);
    vec3 fog_gray = {0.55f, 0.58f, 0.62f};
    fog = vec3_add(vec3_scale(fog, 1.0f - weather * 0.5f), vec3_scale(fog_gray, weather * 0.5f));
    float fog_dist = 150.0f;
    Material eye_mat = world_sub_get(g->world, (int)floorf(eye.x), (int)floorf(eye.y), (int)floorf(eye.z));
    bool underwater = eye_mat == MAT_WATER;
    if (underwater) {
        fog = (vec3){0.05f, 0.18f, 0.28f};
        fog_dist = 14.0f;
    }
    float world_time = (float)now;

    vec3 fwd = (vec3){-sinf(p->yaw) * cosf(p->pitch), sinf(p->pitch), cosf(p->yaw) * cosf(p->pitch)};
    vec3 right = vec3_norm(vec3_cross(fwd, (vec3){0, 1, 0}));
    vec3 up = vec3_cross(right, fwd);
    mat4 view = mat4_look_at(eye, vec3_add(eye, fwd), (vec3){0, 1, 0});
    float aspect = (float)width / (float)height;
    mat4 proj = mat4_perspective(1.05f, aspect, 0.1f, 400.0f);
    mat4 vp = mat4_mul(proj, view);

    llglClearColor(0.1f, 0.12f, 0.18f, 1.0f);
    llglClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    llglDisable(GL_DEPTH_TEST);
    llglUseProgram(r->sky_prog);
    llglUniform3f(r->sky_uRight, right.x, right.y, right.z);
    llglUniform3f(r->sky_uUp, up.x, up.y, up.z);
    llglUniform3f(r->sky_uFwd, fwd.x, fwd.y, fwd.z);
    float tan_half = tanf(1.05f * 0.5f);
    llglUniform2f(r->sky_uTanFov, tan_half * aspect, tan_half);
    llglUniform3f(r->sky_uSunDir, sun.x, sun.y, sun.z);
    llglUniform1f(r->sky_uDayLight, day);
    llglUniform1f(r->sky_uWeather, weather);
    llglUniform1f(r->sky_uTime, world_time);
    llglBindVertexArray(r->sky_buf.vao);
    llglDrawElements(GL_TRIANGLES, r->sky_buf.index_count, GL_UNSIGNED_INT, 0);
    llglEnable(GL_DEPTH_TEST);

    llglUseProgram(r->world_prog);
    llglUniformMatrix4fv(r->world_uVP, 1, GL_FALSE, vp.m);
    llglUniform1f(r->world_uDayLight, day);
    llglUniform3f(r->world_uFogColor, fog.x, fog.y, fog.z);
    llglUniform1f(r->world_uFogDist, fog_dist);
    llglUniform3f(r->world_uCamPos, eye.x, eye.y, eye.z);
    llglUniform1f(r->world_uCutout, 0.0f);
    llglUniform1f(r->world_uWaterAlpha, 1.0f);
    llglUniform1f(r->world_uTime, world_time);
    llglUniform3f(r->world_uSunDir, sun.x, sun.y, sun.z);
    llglUniform1f(r->world_uWaterPass, 0.0f);
    llglActiveTexture(GL_TEXTURE0);
    llglBindTexture(GL_TEXTURE_2D, r->atlas_tex);

    int pcx = ((int)p->pos.x) / (CHUNK_BX * SUB_PER_BIG);
    int pcz = ((int)p->pos.z) / (CHUNK_BZ * SUB_PER_BIG);
    int rebuilt = 0;
    for (int dz = -4; dz <= 4; dz++)
        for (int dx = -4; dx <= 4; dx++) {
            int cx = pcx + dx, cz = pcz + dz;
            if (!world_in_bounds(cx, cz)) continue;
            WorldChunk* c = g->world->chunks[cx][cz];
            if (!c) {
                if (r->chunks[cx][cz]) r->chunks[cx][cz]->valid = false;
                continue;
            }
            ChunkGL* cg = r->chunks[cx][cz];
            if (!cg) {
                cg = calloc(1, sizeof(ChunkGL));
                buf_create(&cg->opaque);
                buf_create(&cg->cutout);
                buf_create(&cg->water);
                r->chunks[cx][cz] = cg;
            }
            if (c->mesh_dirty && rebuilt < 3) {
                build_chunk_mesh(g->world, c, &r->cscratch);
                buf_upload(&cg->opaque, &r->cscratch.opaque);
                buf_upload(&cg->cutout, &r->cscratch.cutout);
                buf_upload(&cg->water, &r->cscratch.water);
                mesh_buffer_free(&r->cscratch.opaque);
                mesh_buffer_free(&r->cscratch.cutout);
                mesh_buffer_free(&r->cscratch.water);
                c->mesh_dirty = false;
                cg->valid = true;
                rebuilt++;
            }
            if (!cg->valid) continue;
            llglBindVertexArray(cg->opaque.vao);
            llglDrawElements(GL_TRIANGLES, cg->opaque.index_count, GL_UNSIGNED_INT, 0);
        }

    llglUniform1f(r->world_uCutout, 1.0f);
    for (int dz = -4; dz <= 4; dz++)
        for (int dx = -4; dx <= 4; dx++) {
            int cx = pcx + dx, cz = pcz + dz;
            if (!world_in_bounds(cx, cz)) continue;
            ChunkGL* cg = r->chunks[cx][cz];
            if (!cg || !cg->valid || cg->cutout.index_count == 0) continue;
            llglBindVertexArray(cg->cutout.vao);
            llglDrawElements(GL_TRIANGLES, cg->cutout.index_count, GL_UNSIGNED_INT, 0);
        }

    build_entities(r, g);
    buf_upload(&r->ent_buf, &r->escratch);
    if (r->ent_buf.index_count > 0) {
        llglBindVertexArray(r->ent_buf.vao);
        llglDrawElements(GL_TRIANGLES, r->ent_buf.index_count, GL_UNSIGNED_INT, 0);
    }

    llglEnable(GL_BLEND);
    llglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    llglDepthMask(GL_FALSE);
    llglUniform1f(r->world_uCutout, 0.0f);
    llglUniform1f(r->world_uWaterAlpha, 1.0f);
    llglUniform1f(r->world_uWaterPass, 1.0f);
    for (int dz = -4; dz <= 4; dz++)
        for (int dx = -4; dx <= 4; dx++) {
            int cx = pcx + dx, cz = pcz + dz;
            if (!world_in_bounds(cx, cz)) continue;
            ChunkGL* cg = r->chunks[cx][cz];
            if (!cg || !cg->valid || cg->water.index_count == 0) continue;
            llglBindVertexArray(cg->water.vao);
            llglDrawElements(GL_TRIANGLES, cg->water.index_count, GL_UNSIGNED_INT, 0);
        }
    llglDepthMask(GL_TRUE);
    llglUniform1f(r->world_uWaterPass, 0.0f);

    build_hud(r, g, width, height);
    buf_upload(&r->hud_buf, &r->escratch);
    mesh_buffer_free(&r->escratch);
    llglDisable(GL_DEPTH_TEST);
    mat4 ortho = mat4_ortho(0, (float)width, (float)height, 0, -1, 1);
    llglUseProgram(r->hud_prog);
    llglUniformMatrix4fv(r->hud_uOrtho, 1, GL_FALSE, ortho.m);
    llglBindVertexArray(r->hud_buf.vao);
    llglDrawElements(GL_TRIANGLES, r->hud_buf.index_count, GL_UNSIGNED_INT, 0);

    llglUseProgram(r->vig_prog);
    llglUniform1f(r->vig_uColdness, p->coldness);
    llglUniform1f(r->vig_uUnderwater, underwater ? 1.0f : 0.0f);
    llglBindVertexArray(r->vig_buf.vao);
    llglDrawElements(GL_TRIANGLES, r->vig_buf.index_count, GL_UNSIGNED_INT, 0);
    llglEnable(GL_DEPTH_TEST);
}
