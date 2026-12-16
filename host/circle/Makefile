# Builds the Pi kernel over circle-stdlib. circle-stdlib's configure picks the Pi model.
# Run it in this folder, in the MSYS2 MINGW64 shell, with the Arm toolchain's bin first on PATH.
# The objects and the kernel go under build/; this folder stays clean.
#
#   make -j16          build/circle/kernel8-rpi4.img, over upstream/circle-stdlib
#   make -j16 QEMU=1   build/circle-qemu/kernel8.img, over upstream/circle-stdlib-qemu

HERE := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT := $(abspath $(HERE)/../..)
ifeq ($(QEMU),1)
STDLIB := $(ROOT)/upstream/circle-stdlib-qemu
OUT := $(ROOT)/build/circle-qemu
else
STDLIB := $(ROOT)/upstream/circle-stdlib
OUT := $(ROOT)/build/circle
endif

ifneq ($(CURDIR),$(OUT))

# Run from host/circle: make again inside build/circle.
.PHONY: all clean
all clean:
	@mkdir -p $(OUT)
	@$(MAKE) --no-print-directory -C $(OUT) -f $(HERE)/Makefile $@

else

include $(STDLIB)/Config.mk

VPATH := $(HERE)
OBJS := main.o kernel.o

include $(CIRCLEHOME)/Rules.mk

.DEFAULT_GOAL := all
.PHONY: all
all: $(TARGET).img

INCLUDE := $(CIRCLE_STDLIB_INCLUDES) $(INCLUDE) -I$(HERE)
LIBS := $(CIRCLE_STDLIB_LIBS)

-include $(DEPS)

endif
