# Builds build/x16bm.exe, the PC build of the core with the SDL back end.
# Run it in the MSYS2 MINGW64 shell: make -j16
#
# DRAW=1 builds build/x16bm-draw.exe with X16BM_DRAW: the line drawing has its own copy of VERA's
# state and gets every change through the queue in core/draw.h. It runs on the same thread.
#
# CHECK=1 builds build/x16bm-check.exe, the DRAW=1 build with X16BM_CHECK: it compares the two copies
# of the state after each frame and logs the first difference.

EXE := build/x16bm.exe
OBJDIR := build/obj
ifeq ($(CHECK),1)
EXE := build/x16bm-check.exe
OBJDIR := build/obj-check
DEFINES := -DX16BM_DRAW -DX16BM_CHECK
else ifeq ($(DRAW),1)
EXE := build/x16bm-draw.exe
OBJDIR := build/obj-draw
DEFINES := -DX16BM_DRAW
endif

CORE_C := $(wildcard core/*.c) core/cpu/fake6502.c
CORE_CXX := core/ymglue.cpp core/extern/ymfm/src/ymfm_opm.cpp
HOST_C := $(wildcard host/sdl/*.c)
STUB_C := $(wildcard stub/*.c)

SRCS := $(CORE_C) $(CORE_CXX) $(HOST_C) $(STUB_C)
OBJS := $(patsubst %,$(OBJDIR)/%.o,$(basename $(SRCS)))

CC := gcc
CXX := g++

SDL_CFLAGS := $(shell pkgconf --cflags sdl2)
SDL_LIBS := $(shell pkgconf --libs sdl2)

# host/ holds host.h. stub/ stands in for the headers and features this build leaves out.
INCLUDES := -Icore -Icore/extern/ymfm/src -Ihost -Istub
OPT := -O3 -DNDEBUG -flto
WARN := -Wall -Werror

CFLAGS := -std=c11 $(OPT) $(WARN) $(DEFINES) $(INCLUDES) $(SDL_CFLAGS) -MMD -MP
CXXFLAGS := -std=c++17 $(OPT) $(WARN) $(DEFINES) $(INCLUDES) $(SDL_CFLAGS) -MMD -MP

# -Wl,--subsystem,console comes after SDL_LIBS, which holds -mwindows.
LDFLAGS := $(OPT) -static-libstdc++ -static-libgcc
LDLIBS := $(SDL_LIBS) -lws2_32 -Wl,--subsystem,console

.PHONY: all clean

all: $(EXE)

$(EXE): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# build/ also holds the card copies of REF.BAT and NEW.BAT. clean leaves them.
clean:
	rm -rf $(OBJDIR) $(EXE)

-include $(OBJS:.o=.d)
