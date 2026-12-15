# Handoff

The plan is `docs/PLAN.md`. This file holds the current state only.

## State

- The folder is set up. `core/` holds the copied x16-emulator files. The project code is `Makefile`
  and `stub/`.
- The folder is a git repo. The last commit is `848a8e1`. `.gitignore` names `upstream/` and `build/`.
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
  2026-09-25. Its submodules are not initialized. It pins `libs/circle` at `7a81e1b`, the tag
  `Step51.1.1`. `upstream/circle` is one commit past that tag.
- `upstream/x16-emulator/build` holds a Release build from MSYS2 MINGW64 with Ninja:
  `x16emu.exe`, 909,353 bytes, and `makecart.exe`, 104,118 bytes. The build script is
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build -j 16`.
  FluidSynth and trace are disabled. CMake found the Windows Python 3.13, not the MSYS2 Python. GCC
  gives one warning, `-Wstringop-overflow` in `ymfm_fm.ipp`. The clone's tree is clean.
- `x16emu.exe` needs `SDL2.dll`, `libz-1.dll` and `libwinpthread-1.dll` from
  `C:\8bitProgramming\msys64\mingw64\bin`. `SDL2.dll` is `sdl2-compat` and loads `SDL3.dll`. Run it
  from the MINGW64 shell, or with that folder on PATH.
- `REF.BAT` and `NEW.BAT` run the payload the same way, side by side.
- With `-warp`, x16emu shows its speed as a percentage in the window title. The title updates
  every 5 s.
- The first benchmark: `NEW.BAT -warp` on the PC runs the payload at 269% to 367% of the X16's
  speed. The figure moves between title updates.
- Phase 0 is done.
- `core/` holds 79 files copied unchanged from `upstream/x16-emulator` at `15ebcbb`: 18 source
  files, the 32 headers they include, `cpu/` whole, `extern/ymfm/` whole, and the upstream
  `LICENSE`.
- The source files in `core/` are `audio.c`, `files.c`, `i2c.c`, `iso_8859_15.c`, `joystick.c`,
  `keyboard.c`, `main.c`, `memory.c`, `rtc.c`, `sdcard.c`, `smc.c`, `timing.c`, `vera_pcm.c`,
  `vera_psg.c`, `vera_spi.c`, `via.c`, `video.c` and `ymglue.cpp`.
- These source files are left out: `cartridge.c`, `debugger.c`, `disasm.c`, `icon.c`, `ieee.c`,
  `javascript_interface.c`, `makecart.c`, `makecart_javascript_interface.c`, `midi.c`,
  `rendertext.c`, `serial.c`, `testbench.c`, `video_win32.c` and `wav_recorder.c`. So are
  `extern/include/gif.h` and `extern/include/stb_image_write.h`.
- `core/` keeps the headers of the left-out files that the kept files include: `cartridge.h`,
  `debugger.h`, `disasm.h`, `icon.h`, `ieee.h`, `midi.h`, `serial.h`, `testbench.h` and
  `wav_recorder.h`. Phase 1 step 3 stubs their calls.
- The kept files include six headers that `core/` lacks. `git_rev.h`, `rom_labels.h` and
  `rom_lst.h` are made by the CMake build. `gif.h`, `stb_image_write.h` and `emscripten.h` are
  left out.
- `core/endian.h` is included by `cpu/registers.h` as `../endian.h`.
- `Makefile` builds `build/x16bm.exe` from `core/` and `host/sdl/`. It runs in the MSYS2 MINGW64
  shell with `make -j16`. It uses gcc with `-O3 -flto -Wall -Werror`, C11 and C++17, and takes the
  SDL2 and zlib flags from `pkgconf`. `make clean` removes `build/obj` and `build/x16bm.exe` only.
- `host/sdl/` does not exist yet.
- `stub/` is on the include path. It holds `git_rev.h`, which defines no `GIT_REV`, and `gif.h`
  and `stb_image_write.h`, whose functions fail. `core/video.c` is unchanged.
- `stub/*.c` is in `SRCS`. `stub/cartridge.c` holds `CART`, which stays `NULL`, and the cartridge
  functions that `main.c` and `memory.c` call. `cartridge_load` fails.
- `stub/wav_recorder.c` records nothing. The emulator register `$9FB6` reads 0,
  `RECORD_WAV_PAUSE`.
- `stub/testbench.c` holds an empty `testbench_init`. `stub/icon.c` returns no icon, so the window
  keeps the default icon. `stub/video_win32.c` holds an empty `video_win32_set_rounded_corners`.
- `make -k -j16` compiles all 25 objects. The link fails on 34 undefined symbols from the left-out
  files: MIDI, the serial port, IEEE and the debugger. The scratchpad log `make6.log` lists them.

## Build baselines

| Build | Command | Time |
| --- | --- | --- |
| Circle libraries and `sample/08-usbkeyboard`, clean, Pi 3 QEMU | In `upstream/circle`, `./makeall -j8`, then `make -j8` in the sample | 26 s |
| x16emu, clean, Release, PC, MSYS2 MINGW64 | In `upstream/x16-emulator`, the two `cmake` commands above | 19 s |
| `build/x16bm.exe`, clean, 25 objects, link fails | `make clean`, then `make -k -j16` | 8.7 s |

## Open questions

PLAN section 5 lists them. None blocks phase 0. The target is the Pi 4. Both ROMs are in scope.
The user has no serial adapter.

## Resume here

PLAN phase 1, step 3: stub each dropped feature until the link succeeds. The headers,
the cartridge, the WAV recorder, the test bench, the icon and the Windows corners are done. Next,
stub the serial port.
