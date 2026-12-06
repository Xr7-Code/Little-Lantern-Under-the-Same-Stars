#ifndef LL_GL_LOADER_H
#define LL_GL_LOADER_H

#include <stdint.h>
#include <stddef.h>

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef float GLfloat;
typedef float GLclampf;
typedef void GLvoid;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef char GLchar;
typedef unsigned int GLbitfield;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_STREAM_DRAW 0x88E0
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_RGBA 0x1908
#define GL_RGB 0x1907
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_REPEAT 0x2901
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_LEQUAL 0x0203
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_TRIANGLES 0x0004
#define GL_LINES 0x0001
#define GL_CULL_FACE 0x0B44
#define GL_BACK 0x0405
#define GL_FRONT 0x0404
#define GL_CCW 0x0901
#define GL_UNPACK_ALIGNMENT 0x0CF5

int llgl_load(void* (*proc_addr)(const char*));

typedef void (*llglGenVertexArraysFn)(GLsizei, GLuint*);
typedef void (*llglBindVertexArrayFn)(GLuint);
typedef void (*llglGenBuffersFn)(GLsizei, GLuint*);
typedef void (*llglBindBufferFn)(GLenum, GLuint);
typedef void (*llglBufferDataFn)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void (*llglBufferSubDataFn)(GLenum, GLintptr, GLsizeiptr, const void*);
typedef void (*llglEnableVertexAttribArrayFn)(GLuint);
typedef void (*llglVertexAttribPointerFn)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef GLuint (*llglCreateShaderFn)(GLenum);
typedef void (*llglShaderSourceFn)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void (*llglCompileShaderFn)(GLuint);
typedef void (*llglGetShaderivFn)(GLuint, GLenum, GLint*);
typedef void (*llglGetShaderInfoLogFn)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef GLuint (*llglCreateProgramFn)(void);
typedef void (*llglAttachShaderFn)(GLuint, GLuint);
typedef void (*llglLinkProgramFn)(GLuint);
typedef void (*llglGetProgramivFn)(GLuint, GLenum, GLint*);
typedef void (*llglGetProgramInfoLogFn)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void (*llglUseProgramFn)(GLuint);
typedef GLint (*llglGetUniformLocationFn)(GLuint, const GLchar*);
typedef void (*llglUniformMatrix4fvFn)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (*llglUniform1fFn)(GLint, GLfloat);
typedef void (*llglUniform2fFn)(GLint, GLfloat, GLfloat);
typedef void (*llglUniform3fFn)(GLint, GLfloat, GLfloat, GLfloat);
typedef void (*llglUniform1iFn)(GLint, GLint);
typedef void (*llglGenTexturesFn)(GLsizei, GLuint*);
typedef void (*llglBindTextureFn)(GLenum, GLuint);
typedef void (*llglTexImage2DFn)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
typedef void (*llglTexParameteriFn)(GLenum, GLenum, GLint);
typedef void (*llglActiveTextureFn)(GLenum);
typedef void (*llglPixelStoreiFn)(GLenum, GLint);
typedef void (*llglViewportFn)(GLint, GLint, GLsizei, GLsizei);
typedef void (*llglClearColorFn)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*llglClearFn)(GLbitfield);
typedef void (*llglEnableFn)(GLenum);
typedef void (*llglDisableFn)(GLenum);
typedef void (*llglDepthFuncFn)(GLenum);
typedef void (*llglBlendFuncFn)(GLenum, GLenum);
typedef void (*llglDrawElementsFn)(GLenum, GLsizei, GLenum, const void*);
typedef void (*llglDrawArraysFn)(GLenum, GLint, GLsizei);
typedef void (*llglDeleteVertexArraysFn)(GLsizei, const GLuint*);
typedef void (*llglDeleteBuffersFn)(GLsizei, const GLuint*);
typedef void (*llglDeleteProgramFn)(GLuint);
typedef void (*llglDeleteShaderFn)(GLuint);
typedef void (*llglDeleteTexturesFn)(GLsizei, const GLuint*);
typedef void (*llglCullFaceFn)(GLenum);
typedef void (*llglDepthMaskFn)(GLboolean);
typedef GLenum (*llglGetErrorFn)(void);

extern llglGenVertexArraysFn llglGenVertexArrays;
extern llglBindVertexArrayFn llglBindVertexArray;
extern llglGenBuffersFn llglGenBuffers;
extern llglBindBufferFn llglBindBuffer;
extern llglBufferDataFn llglBufferData;
extern llglBufferSubDataFn llglBufferSubData;
extern llglEnableVertexAttribArrayFn llglEnableVertexAttribArray;
extern llglVertexAttribPointerFn llglVertexAttribPointer;
extern llglCreateShaderFn llglCreateShader;
extern llglShaderSourceFn llglShaderSource;
extern llglCompileShaderFn llglCompileShader;
extern llglGetShaderivFn llglGetShaderiv;
extern llglGetShaderInfoLogFn llglGetShaderInfoLog;
extern llglCreateProgramFn llglCreateProgram;
extern llglAttachShaderFn llglAttachShader;
extern llglLinkProgramFn llglLinkProgram;
extern llglGetProgramivFn llglGetProgramiv;
extern llglGetProgramInfoLogFn llglGetProgramInfoLog;
extern llglUseProgramFn llglUseProgram;
extern llglGetUniformLocationFn llglGetUniformLocation;
extern llglUniformMatrix4fvFn llglUniformMatrix4fv;
extern llglUniform1fFn llglUniform1f;
extern llglUniform2fFn llglUniform2f;
extern llglUniform3fFn llglUniform3f;
extern llglUniform1iFn llglUniform1i;
extern llglGenTexturesFn llglGenTextures;
extern llglBindTextureFn llglBindTexture;
extern llglTexImage2DFn llglTexImage2D;
extern llglTexParameteriFn llglTexParameteri;
extern llglActiveTextureFn llglActiveTexture;
extern llglPixelStoreiFn llglPixelStorei;
extern llglViewportFn llglViewport;
extern llglClearColorFn llglClearColor;
extern llglClearFn llglClear;
extern llglEnableFn llglEnable;
extern llglDisableFn llglDisable;
extern llglDepthFuncFn llglDepthFunc;
extern llglBlendFuncFn llglBlendFunc;
extern llglDrawElementsFn llglDrawElements;
extern llglDrawArraysFn llglDrawArrays;
extern llglDeleteVertexArraysFn llglDeleteVertexArrays;
extern llglDeleteBuffersFn llglDeleteBuffers;
extern llglDeleteProgramFn llglDeleteProgram;
extern llglDeleteShaderFn llglDeleteShader;
extern llglDeleteTexturesFn llglDeleteTextures;
extern llglCullFaceFn llglCullFace;
extern llglDepthMaskFn llglDepthMask;
extern llglGetErrorFn llglGetError;

#endif
