# Handoff

The plan is `docs/PLAN.md`. This file holds the current state only.

## State

- The folder is set up. `core/` holds the copied x16-emulator files. The project code is `Makefile`
  and `stub/`.
- The folder is a git repo. The last commit is `5f57354`. `.gitignore` names `upstream/` and `build/`.
- `upstream/Maverick-Shark_bmc64` is a shallow clone, read for PLAN section 7. It is 151 MB,
  checked out at branch `3.6`, commit `9820e93`.
- `payload/` holds 6502DOS 0.1.3 Beta 3: `6502DOS.ROM`, `SD.IMG`, `LICENSE` and `NOTICE`, copied
  from `C:\dev\6502DOS\build\release`.
- `tools/mksd.py` is a copy from `C:\dev\6502DOS\tools`.
- `REF.BAT` runs the payload in the PC's x16emu R49 on a copy of the card, `build\REF.IMG`.
- `NEW.BAT` runs the payload the same way in `upstream\x16-emulator\build\x16emu.exe`, on
  `build\NEW.IMG`. It puts `C:\8bitProgramming\msys64\mingw64\bin` first on PATH for the DLLs.
- `upstream/circle` is Circle at `Step51.1.1-1-g20bc3101`, commit
  `20bc3101116de089a9a6deb6d5d909725cbf26be`. Its `Config.mk` comes from
  `./configure -r 3 -p aarch64-none-elf- --qemu`. The libraries and `sample/08-usbkeyboard` are
  built. That sample's `kernel8.img` is 238,888 bytes.
- `sample/08-usbkeyboard` boots in QEMU `raspi3b` with `-device usb-kbd -display none` and
  `-append logdev=ttyS1`. The serial log shows the QEMU USB keyboard at 1.91 s and "Just type
  something!" at 2.07 s. Keys sent with the monitor command `sendkey` appear on the screen. Circle
  reports `SpeedFactor is 1.53` under QEMU.
- The Arm GNU toolchain 15.2.Rel1 `aarch64-none-elf` is in
  `C:\8bitProgramming\arm-gnu-toolchain-15.2.rel1-aarch64-none-elf`. Its `bin` is on the user PATH.
  Circle 51.1.1 is tested with this version.
- QEMU 11.0.91 is in `C:\Program Files\qemu`. It has the machines `raspi3b` and `raspi4b`.
  `raspi4b` has no working USB.
- MSYS2 base 2026-11-20 is in `C:\8bitProgramming\msys64`. It is not on PATH. It holds 870 MB
  before cmake, ninja and python. Its MINGW64 packages are gcc 16.2.0, `sdl2-compat` 2.32.76 over
  `sdl3` 3.4.22, zlib 1.4, cmake 4.5.1, ninja, python 3.14.11 and pkgconf. Its MSYS package `make`
  is 4.4.1. A shell command runs with `MSYSTEM=MINGW64` and
  `C:\8bitProgramming\msys64\usr\bin\bash.exe -lc "..."`.
- `upstream/x16-emulator` builds with CMake. Its `Makefile` calls `cmake`. It needs SDL2, zlib and
  Python 3. FluidSynth is optional and is not installed.
- `upstream/x16-emulator` is at `r49-15-g15ebcbb`, commit
  `15ebcbbf4529117a1101a783e6146b5b0dca7995`, 2026-11-22. This is the commit PLAN section 2 read.
- `upstream/circle-stdlib` is at tag `v21`, commit `4fbab627a86f2bfba1697c1b4d3f310c48be27aa`,
  2026-09-25. It pins `libs/circle` at `7a81e1b`, the tag `Step51.1.1`. `upstream/circle` is one
  commit past that tag.
- In `upstream/circle-stdlib`, the submodules `libs/circle`, `libs/circle-newlib` (`5b9ff4c`) and
  Circle's `addon/wlan/hostap` (`966cab4`) are initialized. The other submodules are not.
- `upstream/circle-stdlib` and those three submodules have the local setting
  `core.autocrlf=false` and are checked out with LF line endings. The global Git setting is
  `core.autocrlf=true`, and newlib's `configure` does not run with CRLF.
- `upstream/circle-stdlib` is configured for the Pi 4, 64 bits: `./configure -r 4 -p
  aarch64-none-elf-`, run in MSYS2 MINGW64 with the Arm toolchain's `bin` first on PATH. It gives
  `AARCH = 64`, `RASPPI = 4`, `-mcpu=cortex-a72` and `NEWLIB_ARCH = aarch64-none-circle`.
- **Trap.** circle-stdlib's `configure` finds the C++ include paths with
  `grep "^ /.*include/c++"` on the output of `g++ -v`. The Windows toolchain prints them as `C:/...`,
  so `configure` stops with "Unable to determine include paths for C++". `tools/csconf.sh` runs it
  from a copy, read through `sed`, that accepts a drive letter in that grep and drops its first
  `cd` line. It runs from the `circle-stdlib` folder and takes `configure`'s options. The file
  itself is not changed.
- **Trap.** MSYS2 has no `makeinfo`. The newlib build stops at `libgloss/doc/porting.info` unless
  `make` gets `MAKEINFO=true`.
- `make -j16 MAKEINFO=true` builds newlib into `install/aarch64-none-circle/lib` (`libc.a`,
  `libm.a`, `libcirclenewlib.a`, `libnosys.a`), Circle's libraries, and the addons SDCard, fatfs,
  qemu and wlan. It gives one warning, `-Wold-style-definition` in `libnosys/sbrk.c`.
- With `STDLIB_SUPPORT = 3`, a Circle sample links only with circle-stdlib's libraries added:
  `make LIBS='...'` with the files of `CIRCLE_STDLIB_LIBS` in circle-stdlib's `Config.mk`. Circle's
  `sample/02-screenpixel` builds that way into `kernel8-rpi4.img`, 524,456 bytes.
  `boot/armstub`'s `make armstub8-rpi4.bin` builds the Pi 4 arm stub, 336 bytes.
- `build/firmware` holds the Pi 4 boot files from `github.com/raspberrypi/firmware`, the commit
  `0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68` that Circle's `boot/Makefile` names: `start4.elf`,
  `fixup4.dat`, `bcm2711-rpi-4-b.dtb` and `LICENCE.broadcom`. It also holds the Pi 3B boot files
  from the same commit: `bootcode.bin`, `start.elf` and `fixup.dat`. A 64-bit kernel on the Pi 3B
  needs no arm stub.
- `build/card02` holds a Pi 4 card for `02-screenpixel`: the firmware, the arm stub, the kernel and
  `host/circle/config.txt`. Each card folder's files go in the root of a FAT32 card.
- `build/card` holds a Pi 4 card: the Pi 4 boot files, `LICENCE.broadcom`, the arm stub,
  `host/circle/config.txt`, `build/circle/kernel8-rpi4.img`, `build/circle-noym/kernel8-rpi4.img`
  as `kernel8-rpi4-noym.img`, and `payload/6502DOS.ROM` and `payload/SD.IMG`. `config.txt` boots
  `kernel8-rpi4.img`; a commented line in it names `kernel8-rpi4-noym.img`.
- `build/card3` holds a Pi 3B card: the Pi 3B boot files, `LICENCE.broadcom`,
  `host/circle/config-pi3.txt` as `config.txt`, `build/circle-pi3/kernel8.img`,
  `build/circle-pi3-noym/kernel8.img` as `kernel8-noym.img`, and `payload/6502DOS.ROM` and
  `payload/SD.IMG`. `config.txt` boots `kernel8.img`; a commented line in it names
  `kernel8-noym.img`.
- `host/circle/` holds the Pi kernel: `Makefile`, `main.cpp`, `kernel.h`, `kernel.cpp` and the
  card's `config.txt`, and `config-pi3.txt` for the Pi 3B. The kernel first builds a
  `CCPUThrottle` at `CPUSpeedMaximum`: Circle otherwise leaves the CPU at its lowest clock, 600
  MHz on the Pi 3B. The kernel does not call its `Update`, so it does not throttle on the SoC's
  temperature. The kernel logs the CPU clock and its maximum in MHz. It starts Circle's screen,
  serial port, logger, interrupts, timer, EMMC and a `CConsole`. `CLogTee` writes each log line to
  the screen and the serial port. It logs the name of a device that fails to start. The `CConsole` reads the serial port and writes to
  `CLogTee`; `CGlueStdioInit` gives it newlib's stdin, stdout and stderr. The kernel mounts `SD:`
  with FatFs, reads `SD:/6502DOS.ROM` through newlib's `fopen` and logs the byte count. It then
  calls `x16_main` with `-warp`, logs the value it returns, and halts.
- The core's defaults open `6502DOS.ROM` and `SD.IMG`. FatFs takes a path with no drive on `SD:`.
- `host/circle/clock.cpp` implements `host_micros` over `CTimer::GetClockTicks64`, Circle's 1 MHz
  system timer, and `host_delay` as a spin on the same timer. `host/circle/files.cpp` implements
  the `host_file_*` calls over newlib's `FILE`, and `access` over `stat`. `host/circle/log.cpp`
  implements `host_log` through `CLogger`, from the source name `x16`, and `host_title` as
  `host_log`. The core sets the title every 5 s; with `-warp` it holds the speed as a percentage of
  8 MHz. circle-newlib's `lseek` takes an `int`, so a file past 2 GB cannot be seeked to its end.
- `host/circle/stubs.cpp` holds the other `host_*` calls. `host_ask_reset` logs its message and
  returns false. The rest do nothing. `host_start`, `host_init` and `host_poll` return true.
  `host_joystick_count` returns 0. `host_audio_open` returns the rate asked for, so the core runs
  ymfm; the core exits when it returns 0. `host_audio_write` drops the samples.
- `make -j16` in `host/circle` builds `build/circle/kernel8-rpi4.img` over `upstream/circle-stdlib`,
  825,256 bytes. `make -j16 QEMU=1` builds `build/circle-qemu/kernel8.img` over
  `upstream/circle-stdlib-qemu`, 746,048 bytes. `make -j16 PI3=1` builds
  `build/circle-pi3/kernel8.img` over `upstream/circle-stdlib-pi3`, 763,632 bytes. The objects go
  to the same folders.
- `NOYM=1` on any of these commands defines `X16BM_NO_YM` for the core and the kernel, and adds
  `-noym` to the folder's name. Under it, `core/audio.c`'s `audio_render` skips the YM2151's block,
  so ymfm renders nothing, its timers stop and its busy flag stays set after a write. The kernel
  logs "This build leaves out the YM2151" before it calls the core. The Pi 3B kernel is 763,632
  bytes.
- The kernel's makefile builds `core/` and `stub/` into `libx16core.a` in the same folder, 28
  objects, and links it. The objects go under `core/` and `stub/` there. They compile with C11 and
  C++17, `-O3 -DNDEBUG -Werror` and Circle's other flags.
- In the kernel's build, `core/main.c`'s `main` is `x16_main`, by `-Dmain=x16_main`. The core
  compiles with `-U_POSIX_C_SOURCE`: circle-stdlib defines it as `200809L`, and four core files
  define it as 1. `core/via.o` compiles with `-Wno-stringop-overflow`: at `-O3` GCC reports
  `via_write`'s default case as writing past `registers[15]`.
- Each symbol the archive needs is defined by a kernel object, the archive, circle-stdlib's
  libraries, `libstdc++`, `libgcc` or `crtbegin.o`. `malloc`, `free`, `calloc`, `memcpy` and
  `memset` come from `libcircle.a`.
- QEMU `raspi4b` runs a Pi 4 kernel with `-kernel` and `-dtb build/firmware/bcm2711-rpi-4-b.dtb`.
  `02-screenpixel` draws its frame and cross. The serial port logs to `-serial`. Screen text stays
  blank: QEMU logs "128bit transfers not yet supported" for Circle's screen DMA. `CEMMCDevice`
  fails: QEMU gives an empty reply to the property tag `0x00038041`, the 1.8 V switch, so the
  X16BareMetal kernel logs "Cannot start the SD card".
- `upstream/circle-stdlib-qemu` is a copy of `upstream/circle-stdlib`, configured with `-r 3 --qemu
  -o NO_SCREEN_DMA_BURST_LENGTH -p aarch64-none-elf-`. Its kernel runs in QEMU `raspi3b`.
  circle-stdlib's `--qemu`, unlike Circle's, does not set `NO_SCREEN_DMA_BURST_LENGTH`; without it
  the screen stays blank in QEMU. With it, the log shows on QEMU's screen.
- `upstream/circle-stdlib-pi3` is a copy of `upstream/circle-stdlib`, configured with `-r 3 -p
  aarch64-none-elf-` for the Pi 3B. It gives `RASPPI = 3`, `AARCH = 64` and `-mcpu=cortex-a53`.
- In each of the three circle-stdlib copies, `libs/circle/Config.mk`'s `DEFINE` line starts
  `-DDEPTH=32`, added by hand. Circle's library, the addons and the kernel compile with it.
  `lib/screen.o`, `lib/bcmframebuffer.o` and `lib/2dgraphics.o` were rebuilt with it, by
  `make -C libs/circle/lib -j16 EXTRAINCLUDE="-isystem <copy>/install/aarch64-none-circle/include"`.
  No addon and no newlib file uses `DEPTH`.
- **Trap.** `DEPTH` is compiled into `libcircle.a`; a kernel that defines it alone disagrees with
  the library. `configure` rewrites `Config.mk`: a new `configure` run takes `-o DEPTH=32` as
  well.
- **Trap.** Circle's translation table maps memory above the ARM's share, the GPU's share with the
  frame buffer, as device memory: uncached, and an unaligned access faults. A CPU loop into the
  frame buffer is slow. Draw in normal memory and copy with `CBcmFrameBuffer::SetArea`.
- **Trap.** MSYS2's login shell has no `git` on PATH. `git clean` in a copy of circle-stdlib runs
  from Git Bash; run in MSYS2 it fails, and newlib's configure then stops on the copied `build`.
- **Trap.** `make` in `host/circle` runs in MSYS2 MINGW64. Run from Git Bash, it stops at once
  with "No rule to make target" for `Rules.mk`.
- **Trap.** circle-stdlib's generated `Config.mk` holds absolute paths. A copy of the folder still
  builds and cleans the original until `configure` runs in the copy. `configure` needs the tracked
  empty folders `build/circle-newlib` and `install`.
- **Trap.** After `configure` runs with other options, newlib's own configure stops: it reports that
  `CFLAGS` has changed since the previous run. `git clean -xdf build install` empties both folders and
  keeps the tracked files; then `configure`, `make clean` and `make` run again.
- `build/QPI.IMG` is the QEMU test card: `tools/mksd.py` on `build/qcard`, which holds
  `6502DOS.ROM` and a copy of `payload/SD.IMG`, with
  `--clusters 66000`, padded to 64 MB. QEMU takes an SD image only in a power-of-2 size. FatFs
  reads `mksd.py`'s default 6016 clusters as FAT16 and does not mount it.
- In QEMU, `halt` under `LEAVE_QEMU_ON_HALT` ends QEMU only with `-semihosting`; without it the
  halt loops on exceptions.
- `qemu-system-aarch64 -M raspi3b -kernel build/circle-qemu/kernel8.img -drive
  file=build/QPI.IMG,if=sd,format=raw -semihosting -serial stdio` logs "Mounted SD:" and "Read
  SD:/6502DOS.ROM: 147456 bytes".
- Circle's `CBcmFrameBuffer` takes a width, a height, a depth, a virtual width and height, a
  display number and a double-buffer flag. A width or height of 0 asks the firmware for the
  display's size; a size outside 640 by 480 to 4096 by 2160 falls back to 640 by 480. A virtual
  size of 0 is the width by the height, twice the height when double-buffered. `Initialize` sends
  the tags and returns false when the firmware gives a zero size or a zero buffer address.
- `WaitForVerticalSync` sends `PROPTAG_WAIT_FOR_VSYNC` and returns when the firmware answers.
  `SetVirtualOffset` sends `PROPTAG_SET_VIRTUAL_OFFSET`, which picks the part of the virtual
  buffer on the display. `SetArea` copies a block of pixels into the buffer, by DMA when
  `SCREEN_DMA_BURST_LENGTH` is set.
- `C2DGraphics`, which `41-screenanimations` uses, double-buffers on a Pi up to the 4: a virtual
  buffer twice the height; each frame it calls `WaitForVerticalSync`, `SetArea` into the hidden
  half, then `SetVirtualOffset` to show that half. On the Pi 5 it has one buffer.
- `screen.h` sets `DEPTH` to 16 unless it is defined. `CScreenDevice` builds its `CBcmFrameBuffer`
  at `DEPTH`, single-buffered, at the kernel options `width` and `height`, which are 0 unless
  `cmdline.txt` sets them. `GetFrameBuffer` returns it. The kernel's log draws into that buffer.
- A 32-bit Circle pixel is `COLOR32`: blue in the low byte, then green, red and alpha. In memory
  that is the order of the X16 frame `host_frame` gets: blue, green, red, then a fourth byte.
- The X16 frame at 2 times is 1280 by 960. In 1920 by 1080 that leaves borders of 320 pixels left
  and right and 60 top and bottom. A 1280 by 960 frame at 32 bits is 4,915,200 bytes; at 60
  frames a second that is 295 MB/s.
- `upstream/x16-emulator/build` holds a Release build from MSYS2 MINGW64 with Ninja:
  `x16emu.exe`, 909,353 bytes, and `makecart.exe`, 104,118 bytes. The build script is
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build -j 16`.
  FluidSynth and trace are disabled. CMake found the Windows Python 3.13, not the MSYS2 Python. GCC
  gives one warning, `-Wstringop-overflow` in `ymfm_fm.ipp`. The clone's tree is clean.
- `x16emu.exe` needs `SDL2.dll`, `libz-1.dll` and `libwinpthread-1.dll` from
  `C:\8bitProgramming\msys64\mingw64\bin`. `SDL2.dll` is `sdl2-compat` and loads `SDL3.dll`. Run it
  from the MINGW64 shell, or with that folder on PATH.
- `REF.BAT` and `NEW.BAT` run the payload the same way, side by side.
- `BM.BAT` runs the payload the same way in `build\x16bm.exe`, on `build\BM.IMG`. It puts
  `C:\8bitProgramming\msys64\mingw64\bin` first on PATH for the DLLs.
- With `-warp`, x16emu shows its speed as a percentage in the window title. The title updates
  every 5 s.
- The first benchmark: `NEW.BAT -warp` on the PC runs the payload at 269% to 367% of the X16's
  speed. The figure moves between title updates.
- Phase 0 is done.
- `core/` holds 79 files copied from `upstream/x16-emulator` at `15ebcbb`: 18 source files, the 32
  headers they include, `cpu/` whole, `extern/ymfm/` whole, and the upstream `LICENSE`.
- Each change to a `core/` file carries a comment that starts `X16BM:`, or ends `// X16BM` on a
  changed line. A search for `X16BM` finds every change. The changed files are `audio.c`,
  `audio.h`, `debugger.h`, `files.c`, `glue.h`, `joystick.c`, `joystick.h`, `keyboard.c`,
  `keyboard.h`, `main.c`, `memory.c`, `memory.h`, `sdcard.c`, `sdcard.h`, `timing.c`, `video.c`
  and `video.h`.
- No file in `core/` includes `SDL.h`. A search for `SDL` in `core/` finds only `X16BM` comments.
  `video.c` includes `math.h`, `stdlib.h` and `string.h` itself. `sdcard.c` uses `int64_t` for
  `Sint64`.
- The source files in `core/` are `audio.c`, `files.c`, `i2c.c`, `iso_8859_15.c`, `joystick.c`,
  `keyboard.c`, `main.c`, `memory.c`, `rtc.c`, `sdcard.c`, `smc.c`, `timing.c`, `vera_pcm.c`,
  `vera_psg.c`, `vera_spi.c`, `via.c`, `video.c` and `ymglue.cpp`.
- These source files are left out: `cartridge.c`, `debugger.c`, `disasm.c`, `icon.c`, `ieee.c`,
  `javascript_interface.c`, `makecart.c`, `makecart_javascript_interface.c`, `midi.c`,
  `rendertext.c`, `serial.c`, `testbench.c`, `video_win32.c` and `wav_recorder.c`. So are
  `extern/include/gif.h` and `extern/include/stb_image_write.h`.
- `core/` keeps the headers of the left-out files that the kept files include: `cartridge.h`,
  `debugger.h`, `disasm.h`, `ieee.h`, `midi.h`, `serial.h`, `testbench.h` and
  `wav_recorder.h`. Phase 1 step 3 stubs their calls. `icon.h` is left out; no kept file
  includes it.
- The kept files include six headers that `core/` lacks. `git_rev.h`, `rom_labels.h` and
  `rom_lst.h` are made by the CMake build. `gif.h`, `stb_image_write.h` and `emscripten.h` are
  left out.
- `core/endian.h` is included by `cpu/registers.h` as `../endian.h`.
- `Makefile` builds `build/x16bm.exe` from `core/` and `host/sdl/`. It runs in the MSYS2 MINGW64
  shell with `make -j16`. It uses gcc with `-O3 -flto -Wall -Werror`, C11 and C++17, and takes the
  SDL2 flags from `pkgconf`. It links no zlib. `make clean` removes `build/obj` and `build/x16bm.exe` only.
- `host/host.h` declares the calls the core makes into the host: `host_start`, `host_stop`,
  `host_init`, `host_shutdown`, `host_frame`, `host_mouse_grab`, `host_cursor`, `host_title`,
  `host_ask_reset`, `host_joystick_count`, `host_joystick_open`, `host_joystick_close`,
  `host_poll`, `host_micros`, `host_delay`,
  `host_audio_open`, `host_audio_close`, `host_audio_write`, `host_audio_space`,
  `host_audio_list`, the `host_file_*` calls and `host_log`. `host/` is on the include path.
- `host_audio_open` takes the device name, the rate and the queue length. `host_audio_write` drops
  the oldest samples when the queue overflows. `host_audio_space` has no caller and no
  implementation.
- `host/sdl/audio.c` implements `host_audio_open`, `host_audio_close`, `host_audio_write` and
  `host_audio_list`. It holds the queue, SDL's callback and the overflow skip that `audio.c` held.
- `audio.c` mixes into its own ring, as upstream does, and passes each new run of samples to
  `host_audio_write` and to the WAV recorder. It holds no SDL call. `AUDIO_MIN`, `AUDIO_MAX` and
  `AUDIO_ABS` replace `SDL_min`, `SDL_max` and `SDL_abs`. `-sound` and `-abufs` work as upstream.
- `host/sdl/display.c` implements `host_init`, `host_shutdown`, `host_frame`, `host_mouse_grab`,
  `host_cursor`, `host_title` and `host_ask_reset`. It opens the window, the renderer and the
  texture as upstream `video_init` did, and takes the window settings from `main.c`'s globals.
  `host_frame` does not wait for the vertical sync. The window has the default icon and no
  Windows 11 rounded corners. `host_sdl_window` has no caller.
- `video.c` calls `host_init` in `video_init`, `host_frame` and then `host_poll` in
  `video_update`, and `host_shutdown` in `video_end`. It grabs the mouse, sets the title and shows
  the stop message box through `host.h`. No core file includes `host/sdl/host_sdl.h`.
- `main.c` and `video.c` show and hide the mouse pointer with `host_cursor`. `main.c` frees a
  pasted text with `free`; a caller of `machine_paste` with `handle_free` allocates the text with
  `malloc`. `machine_paste` has no caller.
- `host/sdl/events.c` implements `host_poll`. It hands keys, mouse buttons, mouse motion, the
  wheel and pad events to the core. It maps each key's scancode to an X16 key number through
  `host_sdl_keynum` in `host/sdl/keymap.c`. It maps each pad button to its SNES bit through
  `host_sdl_pad_bits` in `host/sdl/joystick.c`.
- `host/sdl/joystick.c` implements `host_joystick_count`, `host_joystick_open` and
  `host_joystick_close` over SDL's game controllers. It holds upstream's button map.
- `joystick.c` keeps the pad slots and the latch and clock shifting. It holds no SDL call.
  `joystick_button_down` and `joystick_button_up` take SNES bits, not SDL button numbers.
- `handle_keyboard(down, keynum)` in `keyboard.c` takes an X16 key number and ignores 0.
  `keyboard.c` holds no SDL call. `-log K` prints the key number, not the scancode.
- The emulator command keys are gone, as in the appliance's key patch. Shift+Ctrl+R resets the
  machine; `-noemucmdkeys` and the emulator register `$9FB7` turn it off. Ctrl+M no longer grabs the
  mouse, and Alt+F4 has no handler of its own. `screenshot` in `video.c` has no caller and is marked
  unused.
- The debugger draws nothing; `DEBUGInitUI` takes a `void *` and gets `NULL` for the renderer.
- `host_file_seek` takes a position from the start of the file only. `files.c` seeks only that
  way.
- `host/sdl/files.c` implements the `host_file_*` calls over `SDL_RWops`.
- `files.c` reads and writes through `host_file_*`. It holds no SDL call and no zlib. A path that
  ends `.gz`, `.z` or the like fails to open with a message; upstream unpacked it to a `.tmp` file.
  `x16seek` returns 0 or -1, not the new position.
- `main.c`, `memory.c` and `video.c` read and write the ROM, the NVRAM, the PRG, the BASIC file,
  the machine dump and the `-memorystats` file through `host_file_*`. No core file uses
  `SDL_RWops`. `memory_save` and `video_save` take a `struct host_file *`.
- `host/sdl/start.c` implements `host_start`, which sets SDL's hints and calls `SDL_Init`, and
  `host_stop`, which calls `SDL_Quit`. `main.c` calls them unless `-headless` is given.
- `main.c` times the hostfs calls with `host_micros`.
- `host/sdl/clock.c` implements `host_micros` over SDL's performance counter, and `host_delay`
  with `sleep` and `usleep`.
- `timing.c` paces the emulator with `host_micros` and `host_delay`. It holds no SDL call. It
  counts the time behind in microseconds; upstream counted whole milliseconds.
- `main.c` starts from a fixed configuration: the ROM `6502DOS.ROM` and the card `SD.IMG`, both
  relative to the working folder, and `-rtc -nohostfs -ram 2048 -joy1 -joy2`. The command line
  parser is upstream's and still overrides each value. `main.c` no longer calls `SDL_GetBasePath`.
- `audio.c` defines a global `host_sample_rate`. No call in `host.h` may take that name.
- `stub/` is on the include path. It holds `git_rev.h`, which defines no `GIT_REV`, and `gif.h`
  and `stb_image_write.h`, whose functions fail.
- `stub/*.c` is in `SRCS`. `stub/cartridge.c` holds `CART`, which stays `NULL`, and the cartridge
  functions that `main.c` and `memory.c` call. `cartridge_load` fails.
- `stub/wav_recorder.c` records nothing. The emulator register `$9FB6` reads 0,
  `RECORD_WAV_PAUSE`.
- `stub/testbench.c` holds an empty `testbench_init`. `stub/video_win32.c` holds an empty
  `video_win32_set_rounded_corners`, which no file calls.
- `stub/serial.c` has no device on the serial bus. A bus line reads as the X16 drives it.
  `serial_step` does nothing.
- `stub/midi.c` has no MIDI card and no synth. The card's registers read $9F, open bus, and ignore
  writes. The card raises no IRQ. `midi_synth_render` fills its buffer with silence.
- `stub/ieee.c` has no host file system. Each IEEE call returns -2, "not handled", so the KERNAL
  runs its own code. `ieee_unit` is 8.
- `stub/debugger.c` has no debugger. `DEBUGGetCurrentStatus` returns 0, so the CPU runs on. Every
  other debugger call does nothing. A program can still set `debugger_enabled` through `$9FB0`.
- `make -j16` builds `build/x16bm.exe` from 36 objects. It is 714,979 bytes. It imports
  `SDL2.dll` and `libwinpthread-1.dll`, and no longer `libz-1.dll`. It runs the payload
  with `BM.BAT`.
- The compile gives no warning. The LTO link gives two: `lto-wrapper` uses serial compilation of
  its LTRANS jobs, and `-Wstringop-overflow` in `ymfm_fm.ipp`, the warning the upstream build gives.
  The link has no `-Werror`.

## Build baselines

| Build | Command | Time |
| --- | --- | --- |
| Circle libraries and `sample/08-usbkeyboard`, clean, Pi 3 QEMU | In `upstream/circle`, `./makeall -j8`, then `make -j8` in the sample | 26 s |
| x16emu, clean, Release, PC, MSYS2 MINGW64 | In `upstream/x16-emulator`, the two `cmake` commands above | 19 s |
| `build/x16bm.exe`, clean, 30 objects | `make clean`, then `make -j16` | 8.5 s |
| `build/x16bm.exe`, 5 of 32 objects recompiled, then the LTO link | `make -j16` | 6.5 s |
| `build/x16bm.exe`, clean, 33 objects, first build after a power cut | `make clean`, then `make -j16` | 21.9 s |
| `build/x16bm.exe`, clean, 34 objects | `make clean`, then `make -j16` | 12.3 s |
| `build/x16bm.exe`, clean, 35 objects | `make clean`, then `make -j16` | 9.5 s |
| `build/x16bm.exe`, 1 of 35 objects recompiled, then the LTO link | `make -j16` | 6.3 s |
| `build/x16bm.exe`, 5 of 35 objects recompiled, then the LTO link | `make -j16` | 6.8 s |
| `build/x16bm.exe`, 12 of 36 objects recompiled, then the LTO link | `make -j16` | 6.7 s |
| `build/x16bm.exe`, 13 of 36 objects recompiled, then the LTO link | `make -j16` | 6.8 s |
| `build/x16bm.exe`, 17 of 37 objects recompiled, then the LTO link | `make -j16` | 7.1 s |
| `build/x16bm.exe`, clean, 36 objects | `make clean`, then `make -j16` | 8.1 s |
| `build/x16bm.exe`, 1 of 36 objects recompiled, then the LTO link | `make -j16` | 13.1 s |
| circle-stdlib `configure`, Pi 4, 64 bits | The `configure` copy above, `-r 4 -p aarch64-none-elf-` | 25.9 s |
| circle-stdlib, newlib, Circle and addons, Pi 4, 64 bits | In `upstream/circle-stdlib`, `make clean`, then `make -j16 MAKEINFO=true` | 129.4 s |
| circle-stdlib `configure`, Pi 3, QEMU | The `configure` copy, in `upstream/circle-stdlib-qemu` | 21.6 s |
| circle-stdlib, newlib, Circle and addons, Pi 3, QEMU | In `upstream/circle-stdlib-qemu`, `make clean` (43.8 s), then `make -j16 MAKEINFO=true` | 209.5 s |
| `02-screenpixel`, Pi 4 | `make -j16 LIBS='...'` in the sample | 2.2 s |
| X16BareMetal kernel, Pi 4, clean, 2 objects | In `host/circle`, `make clean`, then `make -j16` | 3.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, 2 objects | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 3.7 s |
| X16BareMetal kernel, Pi 4, clean, 2 objects and `libx16core.a` | In `host/circle`, `make clean`, then `make -j16` | 10.3 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, 2 objects and `libx16core.a` | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 7.7 s |
| X16BareMetal kernel, Pi 4, clean, 5 objects and `libx16core.a` | In `host/circle`, `make clean`, then `make -j16` | 8.2 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, 5 objects and `libx16core.a` | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 7.8 s |
| X16BareMetal kernel, Pi 4, clean, 6 objects and `libx16core.a` | In `host/circle`, `make clean`, then `make -j16` | 9.1 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, 6 objects and `libx16core.a` | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, the kernel calls the core | In `host/circle`, `make clean`, then `make -j16` | 9.0 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, the kernel calls the core | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, with `X16BM_NO_YM` in the source | In `host/circle`, `make clean`, then `make -j16` | 9.0 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, with `X16BM_NO_YM` in the source | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, no YM2151 | In `host/circle`, `make clean QEMU=1 NOYM=1`, then `make -j16 QEMU=1 NOYM=1` | 8.4 s |
| circle-stdlib `configure`, Pi 3B, 64 bits | In `upstream/circle-stdlib-pi3`, `bash ../../tools/csconf.sh -r 3 -p aarch64-none-elf-` | 24.2 s |
| circle-stdlib, newlib, Circle and addons, Pi 3B | In `upstream/circle-stdlib-pi3`, `make clean` (48.4 s), then `make -j16 MAKEINFO=true` | 245.0 s |
| X16BareMetal kernel, Pi 4, clean, with `CCPUThrottle` | In `host/circle`, `make clean`, then `make -j16` | 8.3 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, with `CCPUThrottle` | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.6 s |
| X16BareMetal kernel, Pi 3B, clean | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.7 s |
| X16BareMetal kernel, Pi 3B, clean, no YM2151 | In `host/circle`, `make clean PI3=1 NOYM=1`, then `make -j16 PI3=1 NOYM=1` | 8.0 s |
| X16BareMetal kernel, Pi 4, clean, no YM2151, with `CCPUThrottle` | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.5 s |
| Circle `lib/`, 3 objects at `DEPTH` 32, each copy | `make -C libs/circle/lib -j16 EXTRAINCLUDE=...` | 1.3 s |
| X16BareMetal kernel, Pi 4, clean, `DEPTH` 32 | In `host/circle`, `make clean`, then `make -j16` | 8.5 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, `DEPTH` 32 | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.1 s |
| X16BareMetal kernel, Pi 3B, clean, `DEPTH` 32 | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.1 s |
| X16BareMetal kernel, Pi 4, clean, with `host_frame` | In `host/circle`, `make clean`, then `make -j16` | 8.6 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, with `host_frame` | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.5 s |
| X16BareMetal kernel, Pi 3B, clean, with `host_frame` | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.3 s |

## Open questions

PLAN section 5 lists them. None blocks phase 0. The target is the Pi 3B. The Pi 4 kernel still
builds. Both ROMs are in scope.
The user has no serial adapter.

## Resume here

PLAN phase 1, steps 10 to 12.5 pass and are committed. In step 12.1 the machine dump and the NVRAM
are untested. In 12.2, `host_start` and `host_stop` replace `main.c`'s SDL hints, `SDL_Init` and
`SDL_Quit`, and `host_micros` replaces its performance counter. In 12.3, `host_mouse_grab`,
`host_cursor`, `host_title` and `host_ask_reset` replace the SDL calls in `main.c` and `video.c`,
and `free` replaces `SDL_free`. In 12.4, `host/sdl/joystick.c` takes the game controller calls
from `joystick.c`; it boots, and no game controller was at hand to test it. In 12.5, no `core/`
file includes `SDL.h`, and `core/icon.h` and `stub/icon.c` are deleted. `BM.BAT` boots 6502DOS to
`C:\>`, types, saves a file and rings the bell. Phase 1 is done.

PLAN phase 2, steps 1 to 4 are built. In QEMU `raspi3b`, the kernel mounts the card and logs
"Read SD:/6502DOS.ROM: 147456 bytes". Not yet run on a Pi: `build/card02` (step 2) and
`build/card` (steps 3 and 4). On the Pi, `build/card` shows the same lines on the screen; a
black screen sends the test back to `build/card02`. The Pi 4's EMMC, its screen text and the
`config.txt` HDMI lines are tested only on the Pi. Next is the Pi test, then PLAN phase 3.

PLAN phase 3, steps 1 to 5 are built: the kernel links `libx16core.a`, `host/circle/` holds every
`host_*` call and `access`, and the kernel runs the core with `-warp`. `core/main.c` includes
`ctype.h` for `tolower`. The speed logs every 5 s, not each second as PLAN says: the core's own
measure in `timing.c` runs on 5 s. Step 5 is the `NOYM=1` build. Step 4 passes in QEMU, before
the `CCPUThrottle` change: the QEMU line above on `build/QPI.IMG` logged "Read SD:/6502DOS.ROM:
147456 bytes", "SD card attached." and then `x16` lines at 24%, 25% and 19%, 5 s apart. QEMU's
percentage says nothing of the Pi's. Step 5 and the `CCPUThrottle` change are untested; in QEMU,
`build/circle-qemu-noym/kernel8.img` must add "This build leaves out the YM2151". The kernel in
`build/card02` is the phase 2 kernel; the Pi test of phase 2 still applies to it.

The target is the Pi 3B. The kernel asks for the CPU's maximum clock and logs it. `build/card3` is
the Pi 3B card, untested. On the Pi 3B, the screen must show "CPU clock 1200 MHz, maximum 1200
MHz", "SD card attached." and an `x16` line with a percentage every 5 s. Booting
`kernel8-noym.img` instead, by `config.txt`, gives the speed without the YM2151; the gap is
ymfm's cost. These percentages are the phase 3 answer for the Pi 3B. The user has no Pi 3B yet.

`build/card` is the Pi 4 card, untested; it holds the phase 3 kernel with `CCPUThrottle`. On the
Pi 4, the screen must show the CPU clock equal to its maximum, "Read SD:/6502DOS.ROM: 147456
bytes", "SD card attached." and an `x16` line with a percentage every 5 s. Booting
`kernel8-rpi4-noym.img` instead, by `config.txt`, gives the speed without the YM2151. The Pi 4's
percentages do not answer for the Pi 3B. The Pi 4 test is still to run.

PLAN phase 4, step 1 is done: the frame buffer facts are in the state list above. Step 2 draws
the X16 frame into the screen device's buffer at `DEPTH` 32. Step 2a builds Circle and the three
kernels at `DEPTH` 32. Step 2b is built, untested: `host/circle/video.cpp` holds `host_frame`.
It scales the frame by the largest whole number that fits the display, into a picture in normal
memory, and `CBcmFrameBuffer::SetArea` copies the picture to the frame buffer, centered, by DMA.
Circle maps the frame buffer as device memory. At the first frame `host_frame` clears the screen,
and the log and the core's output go to the serial port only; the speed line is then not on the
screen. The kernel images are 825,464 (Pi 4), 748,304 (QEMU) and 763,840 (Pi 3B) bytes. The test:
in QEMU, `build/circle-qemu/kernel8.img` must show the log, then the 6502DOS screen at 1 times, with
the "Display" line on the serial port. On the Pi 4 at 1920 by 1080, the frame shows at 2 times,
1280 by 960, at 320,60. `build/card` and `build/card3` still hold the 16-bit kernels. There is no
vsync lock: tearing is expected until step 3. QEMU's answer to `PROPTAG_WAIT_FOR_VSYNC` is
unknown.

`build/` is not committed. If it is lost, `make -j16` in `host/circle`, with `PI3=1` for the Pi
3B and `NOYM=1` for no YM2151, rebuilds the kernel. `build/card` and `build/card3` are rebuilt
from the lists above.
