# Builds the Pi kernel over circle-stdlib. circle-stdlib's configure picks the Pi model.
# Run it in this folder, in the MSYS2 MINGW64 shell, with the Arm toolchain's bin first on PATH.
# The objects and the kernel go under build/; this folder stays clean.
#
#   make -j16          build/circle/kernel8-rpi4.img, over upstream/circle-stdlib
#   make -j16 QEMU=1   build/circle-qemu/kernel8.img, over upstream/circle-stdlib-qemu
#   make -j16 PI3=1    build/circle-pi3/kernel8.img, over upstream/circle-stdlib-pi3, for the Pi 3B
#
# NOYM=1 builds the core with X16BM_NO_YM, which leaves out the YM2151, and adds -noym to the
# folder's name, as in build/circle-pi3-noym.
#
# The kernel is built with X16BM_DRAW, which draws VERA's lines on core 2. DRAW=0 leaves it out, so core
# 0 draws them, and adds -nodraw to the folder's name, before -timing.
#
# TIMING=1 builds the kernel with X16BM_TIMING, which adds the parts of a frame's time and the
# gaps in the sound to the status line, and adds -timing to the folder's name.

HERE := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT := $(abspath $(HERE)/../..)
ifeq ($(QEMU),1)
STDLIB := $(ROOT)/upstream/circle-stdlib-qemu
OUT := $(ROOT)/build/circle-qemu
else ifeq ($(PI3),1)
STDLIB := $(ROOT)/upstream/circle-stdlib-pi3
OUT := $(ROOT)/build/circle-pi3
else
STDLIB := $(ROOT)/upstream/circle-stdlib
OUT := $(ROOT)/build/circle
endif
ifeq ($(NOYM),1)
OUT := $(OUT)-noym
endif
ifeq ($(DRAW),0)
OUT := $(OUT)-nodraw
endif
ifeq ($(TIMING),1)
OUT := $(OUT)-timing
endif

ifneq ($(CURDIR),$(OUT))

# Run from host/circle: make again inside build/circle.
.PHONY: all clean
all clean:
	@mkdir -p $(OUT)
	@$(MAKE) --no-print-directory -C $(OUT) -f $(HERE)/Makefile $@

else

include $(STDLIB)/Config.mk

# Rules.mk puts DEFINE in CFLAGS, so this reaches the core and the kernel.
ifeq ($(NOYM),1)
DEFINE += -DX16BM_NO_YM
endif
ifneq ($(DRAW),0)
DEFINE += -DX16BM_DRAW
endif
ifeq ($(TIMING),1)
DEFINE += -DX16BM_TIMING
endif

VPATH := $(HERE)
OBJS := main.o kernel.o audio.o bootmenu.o clock.o datetime.o drop.o files.o input.o joystick.o keymap.o log.o net_socket.o online.o receive.o settings.o stubs.o video.o zone.o

include $(CIRCLEHOME)/Rules.mk

.DEFAULT_GOAL := all
.PHONY: all
all: $(TARGET).img

INCLUDE := $(CIRCLE_STDLIB_INCLUDES) $(INCLUDE) -I$(HERE) -I$(ROOT)/host

# The core and stub/ build into libx16core.a, with the PC build's language standards and
# optimization. The objects go under core/ and stub/ here, by their paths in the repo.
X16_C := $(patsubst $(ROOT)/%,%,$(wildcard $(ROOT)/core/*.c $(ROOT)/stub/*.c)) core/cpu/fake6502.c
X16_CXX := core/ymglue.cpp core/extern/ymfm/src/ymfm_opm.cpp
X16_OBJS := $(X16_C:.c=.o) $(X16_CXX:.cpp=.o)
X16_FLAGS = -O3 -DNDEBUG -Werror -I$(ROOT)/core -I$(ROOT)/core/extern/ymfm/src -I$(ROOT)/host \
	-I$(ROOT)/stub -MMD -MP

# circle-stdlib defines _POSIX_C_SOURCE as 200809L. Some core files define it as 1, which is an
# error under -Werror, so the core gets it undefined. circle-stdlib's _GNU_SOURCE stays.
X16_FLAGS += -U_POSIX_C_SOURCE

# core/main.c defines main, and so does main.cpp here. The core's main is x16_main on the Pi.
core/main.o: X16_FLAGS += -Dmain=x16_main

# At -O3, GCC reports via_write's default case as writing past registers[15]. The callers pass a
# register of 0 to 15, and 15 has its own case.
core/via.o: X16_FLAGS += -Wno-stringop-overflow

$(X16_C:.c=.o): %.o: $(ROOT)/%.c
	@mkdir -p $(dir $@)
	@echo "  CC    $@"
	@$(CC) $(CFLAGS) -std=c11 $(X16_FLAGS) -c -o $@ $<

$(X16_CXX:.cpp=.o): %.o: $(ROOT)/%.cpp
	@mkdir -p $(dir $@)
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(X16_FLAGS) -c -o $@ $<

libx16core.a: $(X16_OBJS)
	@echo "  AR    $@"
	@rm -f $@
	@$(AR) rcs $@ $^

# Rules.mk reads the image's prerequisites before LIBS is set here.
$(TARGET).img: libx16core.a
WIFI_LIBS := $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a
LIBS := libx16core.a $(CIRCLEHOME)/lib/sound/libsound.a $(WIFI_LIBS) $(CIRCLE_STDLIB_LIBS)
EXTRACLEAN := $(X16_OBJS) $(X16_OBJS:.o=.d)

# CScheduler::Yield goes through online.cpp, which keeps the scheduler on one core.
LDFLAGS += --wrap=_ZN10CScheduler5YieldEv

-include $(DEPS) $(X16_OBJS:.o=.d)

endif
