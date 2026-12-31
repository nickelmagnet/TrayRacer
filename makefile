CXX := g++
CC  := gcc
AR  := ar

BIN := bin
BUILD := build

CONFIG ?= Debug

# parallel builds by default
MAKEFLAGS += -j$(shell nproc)

TARGET := $(BIN)/$(CONFIG)/TrayRacer
GLFW_LIB := $(BIN)/$(CONFIG)/lib/libglfw.a

# Single source of truth for include paths + C++ standard: compile_flags.txt
# (clangd reads the same file). Edit flags there, not here.
FLAGS_FILE := compile_flags.txt
ifeq ($(wildcard $(FLAGS_FILE)),)
    $(error $(FLAGS_FILE) not found)
endif
SHARED_FLAGS := $(shell cat $(FLAGS_FILE))
# -xc++ is clangd-only; -std=c++XX must not reach the C compiles
CPPFLAGS := $(filter-out -xc++ -std=%,$(SHARED_FLAGS))
CXXSTD   := $(filter -std=%,$(SHARED_FLAGS))

ifeq ($(CONFIG),Debug)
    CXXFLAGS := $(CXXSTD) -Wall -Wextra -MMD -MP -O0 -g
    CFLAGS   := -std=c11 -Wall -Wextra -MMD -MP -O0 -g -D_GLFW_X11 -D_GNU_SOURCE
else ifeq ($(CONFIG),Release)
    CXXFLAGS := $(CXXSTD) -Wall -Wextra -MMD -MP -O2
    CFLAGS   := -std=c11 -Wall -Wextra -MMD -MP -O2 -D_GLFW_X11 -D_GNU_SOURCE
else
    $(error CONFIG must be Debug or Release)
endif

LDLIBS := -lvulkan

CPP_SRC := $(wildcard \
	core/*.cpp \
	core/Input/*.cpp \
	core/ImGui/*.cpp \
	app/*.cpp \
	app/TrayRacer/*.cpp \
	vendor/imgui/*.cpp)

CPP_SRC += \
	vendor/imgui/backends/imgui_impl_glfw.cpp \
	vendor/imgui/backends/imgui_impl_vulkan.cpp

CPP_OBJ := $(patsubst %.cpp,$(BUILD)/$(CONFIG)/%.o,$(CPP_SRC))

GLFW_SRC := $(wildcard vendor/glfw/src/*.c)
GLFW_OBJ := $(patsubst %.c,$(BUILD)/$(CONFIG)/%.o,$(GLFW_SRC))

.PHONY: all clean test run glfw debug release

all: $(TARGET)

$(TARGET): $(CPP_OBJ) | $(GLFW_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(CPP_OBJ) $(GLFW_LIB) $(LDLIBS) -o $@

$(GLFW_LIB): $(GLFW_OBJ)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

# C++ objects rebuild when compile_flags.txt changes (e.g. the -std bump)
$(BUILD)/$(CONFIG)/%.o: %.cpp $(FLAGS_FILE)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/$(CONFIG)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

glfw: $(GLFW_LIB)

debug:
	@$(MAKE) CONFIG=Debug all > debug.log 2>&1 || (echo "Debug build failed" && cat debug.log && rm -f debug.log && exit 1)
	@rm -f debug.log
	@echo "Debug build succeeded."

release:
	@$(MAKE) CONFIG=Release all > release.log 2>&1 || (echo "Release build failed" && cat release.log && rm -f release.log && exit 1)
	@rm -f release.log
	@echo "Release build succeeded."

test:
	@$(MAKE) debug
	./$(BIN)/Debug/TrayRacer

run:
	@$(MAKE) release
	./$(BIN)/Release/TrayRacer

clean:
	rm -rf $(BUILD) $(BIN)

-include $(CPP_OBJ:.o=.d) $(GLFW_OBJ:.o=.d)
