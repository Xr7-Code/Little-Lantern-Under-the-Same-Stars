CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
LDFLAGS ?=
BUILD := build
GLFW_CFLAGS := $(shell pkg-config --cflags glfw3 2>/dev/null)
GLFW_LIBS := $(shell pkg-config --libs glfw3 2>/dev/null)
HAVE_GLFW := $(if $(GLFW_LIBS),1,0)
GLFW_SHIM_FLAG := $(if $(GLFW_LIBS),,-DLL_GLFW_CI_SHIM)

CORE_SRCS := \
	src/core/util.c \
	src/core/noise.c \
	src/world/blocks.c \
	src/world/chunk.c \
	src/world/world.c \
	src/gen/terrain.c \
	src/gen/trees.c \
	src/render/atlas.c \
	src/render/mesh.c \
	src/game/player.c \
	src/game/followers.c \
	src/game/creatures.c \
	src/game/weather.c \
	src/game/inventory.c \
	src/game/game.c \
	src/audio/audio.c

GL_SRCS := \
	src/render/gl_loader.c \
	src/render/renderer.c \
	src/platform/platform_glfw.c

CORE_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(CORE_SRCS))
GL_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(GL_SRCS))

.PHONY: all test clean syntax-check

all: ll_test
ifeq ($(HAVE_GLFW),1)
all: ll
else
$(warning libglfw3 nicht gefunden - baue nur Headless-Test; Installation: sudo apt install libglfw3-dev)
endif

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

$(BUILD)/ll_test: $(CORE_OBJS) $(BUILD)/tests/headless_test.o
	$(CC) $^ -o $@ $(LDFLAGS) -lm

$(BUILD)/tests/headless_test.o: tests/headless_test.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

ll_test: $(BUILD)/ll_test

test: $(BUILD)/ll_test
	$(BUILD)/ll_test

ll: $(CORE_OBJS) $(GL_OBJS) $(BUILD)/src/main.o
	$(CC) $^ -o $@ $(LDFLAGS) $(GLFW_LIBS) -lm

$(BUILD)/src/main.o: src/main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -c $< -o $@

$(BUILD)/src/render/gl_loader.o: src/render/gl_loader.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -c $< -o $@

$(BUILD)/src/render/renderer.o: src/render/renderer.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -c $< -o $@

$(BUILD)/src/platform/platform_glfw.o: src/platform/platform_glfw.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Isrc -Ithird_party $(GLFW_SHIM_FLAG) $(GLFW_CFLAGS) -c $< -o $@

syntax-check:
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -fsyntax-only src/main.c
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -fsyntax-only src/render/gl_loader.c
	$(CC) $(CFLAGS) -Isrc $(GLFW_CFLAGS) -fsyntax-only src/render/renderer.c
	@echo "syntax check ok"

clean:
	rm -rf $(BUILD) ll ll_test
