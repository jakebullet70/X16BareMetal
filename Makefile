# Builds build/x16bm.exe, the PC build of the core with the SDL back end.
# Run it in the MSYS2 MINGW64 shell: make -j16

EXE := build/x16bm.exe
OBJDIR := build/obj

CORE_C := $(wildcard core/*.c) core/cpu/fake6502.c
CORE_CXX := core/ymglue.cpp core/extern/ymfm/src/ymfm_opm.cpp
HOST_C := $(wildcard host/sdl/*.c)
STUB_C := $(wildcard stub/*.c)

SRCS := $(CORE_C) $(CORE_CXX) $(HOST_C) $(STUB_C)
OBJS := $(patsubst %,$(OBJDIR)/%.o,$(basename $(SRCS)))

CC := gcc
CXX := g++

SDL_CFLAGS := $(shell pkgconf --cflags sdl2 zlib)
SDL_LIBS := $(shell pkgconf --libs sdl2 zlib)

# host/ holds host.h. stub/ stands in for the headers and features this build leaves out.
INCLUDES := -Icore -Icore/extern/ymfm/src -Ihost -Istub
OPT := -O3 -DNDEBUG -flto
WARN := -Wall -Werror

CFLAGS := -std=c11 $(OPT) $(WARN) $(INCLUDES) $(SDL_CFLAGS) -MMD -MP
CXXFLAGS := -std=c++17 $(OPT) $(WARN) $(INCLUDES) $(SDL_CFLAGS) -MMD -MP

# -Wl,--subsystem,console comes after SDL_LIBS, which holds -mwindows.
LDFLAGS := $(OPT) -static-libstdc++ -static-libgcc
LDLIBS := $(SDL_LIBS) -Wl,--subsystem,console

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
