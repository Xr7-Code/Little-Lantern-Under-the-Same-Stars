#ifndef GLFW3_CI_SHIM_H
#define GLFW3_CI_SHIM_H
#include <stddef.h>
typedef struct GLFWwindow GLFWwindow;
typedef struct GLFWmonitor GLFWmonitor;
typedef void (*GLFWscrollfun)(GLFWwindow*, double, double);
typedef void (*GLFWcursorposfun)(GLFWwindow*, double, double);
typedef void (*GLFWglproc)(void);
#define GLFW_TRUE 1
#define GLFW_FALSE 0
#define GLFW_PRESS 1
#define GLFW_RELEASE 0
#define GLFW_KEY_SPACE 32
#define GLFW_KEY_1 49
#define GLFW_KEY_2 50
#define GLFW_KEY_3 51
#define GLFW_KEY_4 52
#define GLFW_KEY_5 53
#define GLFW_KEY_6 54
#define GLFW_KEY_7 55
#define GLFW_KEY_8 56
#define GLFW_KEY_9 57
#define GLFW_KEY_A 65
#define GLFW_KEY_D 68
#define GLFW_KEY_E 69
#define GLFW_KEY_F 70
#define GLFW_KEY_G 71
#define GLFW_KEY_S 83
#define GLFW_KEY_W 87
#define GLFW_KEY_ESCAPE 256
#define GLFW_KEY_LEFT_SHIFT 340
#define GLFW_KEY_LEFT_CONTROL 341
#define GLFW_MOUSE_BUTTON_LEFT 0
#define GLFW_MOUSE_BUTTON_RIGHT 1
#define GLFW_CURSOR 0x00034001
#define GLFW_CURSOR_DISABLED 0x00034002
#define GLFW_RAW_MOUSE_MOTION 0x0002200D
#define GLFW_CONTEXT_VERSION_MAJOR 0x00022002
#define GLFW_CONTEXT_VERSION_MINOR 0x00022003
#define GLFW_OPENGL_PROFILE 0x00022008
#define GLFW_OPENGL_CORE_PROFILE 0x00032001
#define GLFW_OPENGL_FORWARD_COMPAT 0x00022006
int glfwInit(void);
void glfwTerminate(void);
void glfwWindowHint(int hint, int value);
GLFWwindow* glfwCreateWindow(int width, int height, const char* title, GLFWmonitor* monitor, GLFWwindow* share);
void glfwDestroyWindow(GLFWwindow* window);
void glfwSetWindowUserPointer(GLFWwindow* window, void* pointer);
void* glfwGetWindowUserPointer(GLFWwindow* window);
void glfwSetScrollCallback(GLFWwindow* window, GLFWscrollfun cb);
void glfwSetCursorPosCallback(GLFWwindow* window, GLFWcursorposfun cb);
void glfwMakeContextCurrent(GLFWwindow* window);
void glfwSetInputMode(GLFWwindow* window, int mode, int value);
void glfwSwapInterval(int interval);
int glfwWindowShouldClose(GLFWwindow* window);
void glfwPollEvents(void);
int glfwGetKey(GLFWwindow* window, int key);
int glfwGetMouseButton(GLFWwindow* window, int button);
void glfwGetCursorPos(GLFWwindow* window, double* xpos, double* ypos);
void glfwSwapBuffers(GLFWwindow* window);
GLFWglproc glfwGetProcAddress(const char* name);
void glfwGetFramebufferSize(GLFWwindow* window, int* width, int* height);
double glfwGetTime(void);
#endif
