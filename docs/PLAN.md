# X16BareMetal plan

X16BareMetal runs the Commander X16 emulator on a Raspberry Pi with no operating system. The Pi
powers on into the X16. The emulator core is x16-emulator. The bare metal layer is Circle. The
model is BMC64.

A line marked **Read** states a fact read from a source tree. A line marked **Check** states
something not yet read or measured; the step that depends on it checks it first.

## 1. Goal

- The Pi boots from its SD card into the emulated X16 with no prompt, in a few seconds.
- The X16 runs at 100% speed, 8 MHz, at 60 frames a second, with no tearing.
- A USB keyboard types into the X16.
- The X16 reads and writes its own SD card.
- Sound plays over HDMI or the analog jack.
- 6502DOS is the first payload. The stock X16 ROM is the second.

Out of scope for the first release: the debugger, the GIF and WAV recorders, MIDI, the 65C816,
cartridges, the host file system, the serial port, the test bench, a network.

## 2. Sources read

| Source | Commit | Date |
|---|---|---|
| x16-emulator | `15ebcbb` | 2026-11-22 |
| Circle | `20bc310`, Release 51.1.1 | 2026-11-21 |
| BMC64 | README, CHANGELOG and `make_all.sh` only | v5.6.0 |
| `Maverick-Shark/bmc64`, branch `3.6` | `9820e93` | 2020-04-04 |
| `CommanderCoder/raspberry-pi-sdl` | `e7079f4` | 2014-12-22 |

### x16-emulator

**Read.** `src/*.c` holds 15,605 lines. The YM2151 is ymfm, C++, in `src/extern/ymfm`, behind
`ymglue.cpp`. The CPU is `src/cpu/fake6502.c`. `src/cpu/tables.h` and `mnemonics.h` are in the
repo; CMake remakes them with `buildtables.py`. The repo also has a plain `Makefile`.

**Read.** `emulator_loop` in `main.c` is the whole machine. Each pass calls `step6502`,
`vera_spi_step`, `video_step` and `i2c_step`. When `video_step` reports a new frame it calls
`video_update`, then `timing_update`. It calls `audio_render` and raises `irq6502`.

**Read.** The SDL calls, counted per file:

| File | `SDL_` uses | What they do | Port |
|---|---|---|---|
| `keyboard.c` | 109 | `keynum_from_SDL_Scancode` maps a scancode to an X16 key number; `handle_keyboard` queues it with `i2c_kbd_buffer_add`. | Replace the table with one from USB HID usage codes. |
| `video.c` | 71 | The window, the texture, the present in `video_update`, the event loop, the mouse, a message box. The renderer writes `framebuffer`, 640 by 480, 4 bytes a pixel, blue first. | Keep the renderer. Move the window and the events behind `host.h`. |
| `debugger.c` | 42 | The debugger. | Drop. |
| `main.c` | 40 | Start-up, the command line, NVRAM save, the performance counter. | Rewrite the start-up; keep `emulator_loop`. |
| `joystick.c` | 25 | SDL game controllers to SNES pad bits. | Replace with Circle gamepads. |
| `ieee.c` | 23 | The host file system. | Drop. |
| `audio.c` | 21 | The audio device, its lock, `SDL_min` and `SDL_max`. It mixes PSG, PCM and YM. | Keep the mixer. Move the device behind `host.h`. |
| `files.c` | 17 | `x16open`, `x16read`, `x16write`, `x16seek` over `SDL_RWops`, with zlib for `.gz`. | Rewrite over the host's file calls, with no zlib. |
| `memory.c` | 13 | `memory_save` and the usage report. | Cut both. |
| `icon.c`, `rendertext.c`, `wav_recorder.c`, `video_win32.c` | 12, 11, 9, 5 | The icon, debugger text, the recorder, Windows corners. | Drop. |
| `timing.c` | 2 | `SDL_GetTicks`, then `usleep` to hold the speed. | Replace with the host clock. |

**Read.** These files hold no SDL call: `cpu/`, `via.c`, `vera_spi.c`, `vera_psg.c`,
`vera_pcm.c`, `i2c.c`, `smc.c`, `rtc.c`, `sdcard.c`, `ymglue.cpp`. `sdcard.c` reaches the card
image only through `x16open`, `x16seek`, `x16read` and `x16write`, 512 bytes at a time.

**Read.** The audio rate is 25,000,000 / 512, which is 48,828 Hz. `MHZ` defaults to 8.

### Circle

**Read.** Circle has these headers: `screen.h`, `bcmframebuffer.h`, `2dgraphics.h`,
`multicore.h`, `timer.h`, `usertimer.h`, a `sound` folder, `usb/usbkeyboard.h`,
`usb/usbmouse.h` and a set of `usb/usbgamepad*.h`. Its addons include `SDCard`, `fatfs`, `vc4`
and `rtc`. Its samples include `02-screenpixel`, `08-usbkeyboard`, `12-pwmsound`, `15-files`,
`27-usbgamepad`, `34-sounddevices` and `41-screenanimations`.

**Check.** The exact classes and calls for a vsync-locked frame, HDMI sound and a second core.
Each phase below reads the matching sample first.

**Check.** Which Pi models Circle 51.1.1 and circle-stdlib support, and in 32 or 64 bits.

### 6502DOS, the payload

**Read.** `payload/6502DOS.ROM` is 147,456 bytes, 9 banks of 16 KB. `payload/6502DOS.IMG` is 4 MB, with
an MBR and one FAT32 partition of type `$0C` at sector 2048. 6502DOS runs in x16emu with
`-rtc -nohostfs`. It reads the card through VERA's SPI, the keyboard through the SMC over I2C,
and the clock through the RTC over I2C. Its bell uses a VERA PSG voice.

**Check.** Whether any program on the 6502DOS card writes to the YM2151.

## 3. Design

### The host layer

The core never calls SDL or Circle. It calls `host.h`. Two back ends implement it.

| Back end | Folder | Use |
|---|---|---|
| SDL | `host/sdl` | Runs on the PC. Every core change is tried here first. |
| Circle | `host/circle` | Runs on the Pi. |

`host.h`, first draft:

| Call | Does |
|---|---|
| `host_frame(pixels)` | Shows one 640 by 480 frame and waits for the display's vertical sync. |
| `host_poll()` | Delivers pending key, mouse and pad events to the core. |
| `host_micros()` | Returns a clock in microseconds. |
| `host_audio_write(samples, count)` | Queues stereo 16-bit samples. |
| `host_audio_space()` | Returns how many samples the queue can take. |
| `host_file_*` | Open, read, write, seek, size, close. |
| `host_log(text)` | Writes a line to the console or the serial port. |

The core calls into the host for output. The host calls three core entries for input:
`handle_keyboard` with an X16 key number, the mouse entry, and the joystick entry.

### Folders

| Folder | Holds |
|---|---|
| `core/` | The x16-emulator files that are kept, with small marked changes. |
| `host/sdl/` | The PC back end. |
| `host/circle/` | The Pi back end and the Circle kernel. |
| `upstream/` | Clones of x16-emulator and circle-stdlib. Not edited. Not committed. |
| `payload/` | The 6502DOS ROM, its card image, its `LICENSE` and `NOTICE`. |
| `tools/` | `mksd.py` from 6502DOS, which makes a FAT32 card image from a folder. |
| `build/` | Build output. Not committed. |
| `docs/` | This plan and `HANDOFF.md`. |

### Cores

| Core | Runs |
|---|---|
| 0 | The 6502, VERA without the drawing of its lines, the I/O chips, sound and every interrupt |
| 1 | The copy to the frame buffer and the vertical sync |
| 2 | The drawing of VERA's lines, and `host_frame`. With `DRAW=0`, nothing: core 0 does both. |
| 3 | Nothing |

### VERA's drawing on core 2

Core 0 keeps VERA's registers, its memory, its address ports, FX, the scan position and the
interrupts. Core 2 keeps its own copy of what the drawing reads: the 128 KB of video memory, the
palette, the sprites, the layer registers and composer registers 0 to 7. Core 0 sends each change
and each line through one queue, in the order they happen. Core 2 applies them in that order, so a
line is drawn from the state it had on core 0, whatever the delay. The two cores share no other
VERA state.

A message is one 32-bit word: a 4-bit type and up to 28 bits of data.

| Message | Data | Sent by |
|---|---|---|
| `RAM` | A 17-bit address, a byte | Every write to `video_ram` |
| `PORT` | The same | A write that also reaches the palette or the sprites. It follows the `RAM` message: with FX the two bytes can differ. |
| `COMPOSER` | A register from 0 to 7, a byte | `video_write` |
| `LAYER` | A layer, a register, a byte | `video_write` |
| `LINE` | The 16-bit line, the scan position from 0 to 800, the warp skip flag | Each call of `render_line` |
| `CLEAR` | None | The clearing of `framebuffer` when the video mode changes |
| `FRAME` | The activity LED's level | `video_update` |

- **The queue.** One core writes it and one reads it, so it needs no lock. It holds 16,384 messages,
  64 KB. Core 0 makes its messages visible, and wakes core 2, at each `LINE` and `FRAME` and when
  the queue is full. When the queue is full, core 0 waits.
- **Order between the cores.** Core 0 stores the write position with release order and core 2 loads
  it with acquire order. The read position works the same way in the other direction.
- **Collisions.** The 6502 reads the sprite collisions of a frame after line 480 starts. There, core
  0 waits until the queue is empty, then takes the collisions from core 2 and clears them.
- **Reset.** `video_reset` waits until the queue is empty, then copies the state to core 2's side
  itself. It sends no messages.
- **The frame.** On `FRAME`, core 2 draws the activity LED and calls `host_frame`. Core 0 calls
  `host_poll` and `timing_update` as before.
- **Newlib.** Core 2 does not call newlib or the firmware. The set-up in `host_frame`'s first call,
  `start` in `host/circle/video.cpp`, does both and stays on core 0.

In `core/video.c` the drawing code, from `refresh_layer_properties` to `render_line`, stays where it
is. A header before it renames the state it uses to core 2's copy, and one after it takes the names
back. `core/draw.h` holds the queue and the copy. Each write site gets one marked line. `X16BM_DRAW`
turns all of it on; without it the file works as it does now.

`host.h` gets two calls. On the Pi, `host_draw_wake` wakes core 2, whose loop calls the core's
`video_draw`. On the PC it calls `video_draw` at once, on the same thread. `host_draw_start` does
the set-up for the first frame.

What it frees on core 0 at the most, on the Pi 4 with `MUSIC` playing: `vera` 3.5 ms and `draw` 1.1 ms
a frame. The queue and the wait at line 480 take some of it back. **Check** by the timing line in step 6.

### The X16's SD card

Two ways to hold it. The project uses the image file.

| Way | For | Against |
|---|---|---|
| An image file, `6502DOS.IMG`, on the Pi's FAT boot partition, read with FatFs | Simple. The PC copies one file. `sdcard.c` stays as it is. | Every sector passes through two file systems. |
| A second partition on the Pi's card, read as raw sectors | The Pi's card is the X16's card. Fast. | `sdcard.c` must offset each sector. The X16 ROM must find its partition at the place it expects. |

### Licence

x16-emulator is BSD 2-clause. Circle is GPL-3.0. The linked result is GPL-3.0. The kept files
keep their notices. The X16 stock ROM has its own licence; phase 12 reads it before any release
holds that ROM.

## 4. Phases

Each phase ends at a thing the user can see or measure. Each step is one small change.

### Phase 0: tools and baseline

1. The target is the Pi 4. Read the two SDL-on-Circle repos and the BMC64 fork (section 7).
2. Install the Arm GNU toolchain `aarch64-none-elf`.
3. Clone x16-emulator and circle-stdlib into `upstream/`. Record both commits in HANDOFF.
4. Build upstream x16emu on the PC as it stands, with MSYS2 MinGW and SDL2. Record the build
   time.
5. Run `REF.BAT` and the fresh build side by side on the payload. They must match.
6. Measure the PC build's speed in warp mode, as a percentage. That number is the first
   benchmark.

Done when: upstream x16emu builds here and boots 6502DOS.

### Phase 1: the core and the host layer, on the PC

1. Copy the kept files into `core/`. Leave out the dropped files of section 2.
2. Write a makefile that builds `core/` and `host/sdl/` into `build/x16bm.exe`.
3. Stub each dropped feature until the link succeeds: the debugger, the recorders, MIDI, the test
   bench, the cartridge, the host file system, the serial port.
4. Write `host.h`.
5. Move the window, the texture and the present out of `video.c` into `host/sdl/`.
6. Move the event loop out of `video.c` into `host/sdl/`.
7. Change `handle_keyboard` to take an X16 key number. Move the SDL scancode table into
   `host/sdl/`.
8. Move the audio device out of `audio.c`. Replace `SDL_min`, `SDL_max` and `SDL_abs`.
9. Rewrite `files.c` over `host_file_*`, with no zlib and no `SDL_RWops`.
10. Replace `SDL_GetTicks` and `usleep` in `timing.c` with `host_micros` and `host_delay`.
11. Replace the command line in `main.c` with a fixed configuration: the ROM path, the card path,
    RTC on, host file system off, 2048 KB of banked RAM, joystick ports 1 and 2 on.
12. Take the last SDL out of `core/`, in five parts:
    1. Replace `SDL_RWops` in `main.c`, `memory.c` and `video.c` with `host_file_*`.
    2. Move `SDL_Init`, the SDL hints, `SDL_Quit` and `SDL_GetPerformanceCounter` out of `main.c`.
    3. Move the cursor, the mouse grab, the title, the message box and the clipboard's
       `SDL_free` out of `main.c` and `video.c`.
    4. Move the game controller code of `joystick.c` into `host/sdl/`.
    5. Remove each `#include <SDL.h>`. Confirm that a search for `SDL` in `core/` finds only
       `X16BM` comments.

Done when: `build/x16bm.exe` boots 6502DOS on the PC, types, saves a file to the card and rings
the bell, and `core/` holds no SDL.

### Phase 2: a Circle kernel on the Pi

1. Build circle-stdlib for the target Pi. Record the build time.
2. Build Circle's `02-screenpixel` sample. Put it on a card. Boot the Pi.
3. Write `host/circle/kernel.cpp`: it starts, mounts the card with FatFs, and logs to the screen
   and the serial port.
4. Read `6502DOS.ROM` from the card and log its size.

Done when: the Pi boots the kernel and logs 147,456.

### Phase 3: the core on the Pi, no display

1. Write the makefile that links `core/` with `host/circle/`.
2. Write the Circle back end's `host_micros`, `host_delay`, `host_log` and `host_file_*`.
3. Stub `host_frame`, `host_poll` and the audio calls.
4. Run `emulator_loop` with the speed limit off. Log the speed each second, as a percentage of
   8 MHz.
5. Log the same with the YM2151 left out, to find what ymfm costs.

Done when: the serial log shows the speed. This is the go or no-go for the chosen Pi. Under 100%
means a faster Pi, a second core for sound, or a leaner renderer, before any more work.

### Phase 4: video

1. Read Circle's `02-screenpixel` and `41-screenanimations` for the frame buffer and the vsync
   wait. `CBcmFrameBuffer::WaitForVerticalSync` sends the firmware mailbox tag
   `PROPTAG_WAIT_FOR_VSYNC` and has no Pi model test.
2. Write `host_frame`: scale the 640 by 480 frame by 2 into a 1920 by 1080 display at 60 Hz, with
   borders. The user's TV shows black for 640 by 480 (section 7).
3. Lock the frame to the vertical sync, with two buffers.
4. Add 1280 by 720 and plain 640 by 480 as choices.

Done when: the 6502DOS prompt shows on the monitor with no tearing.

### Phase 5: keyboard

1. Read Circle's `08-usbkeyboard` for the raw key report.
2. Write the table from USB HID usage codes to X16 key numbers.
3. Feed key down and key up to `handle_keyboard` from `host_poll`.
4. Handle a keyboard plugged in after boot.

Done when: every key of a US keyboard types the same in 6502DOS on the Pi as in `REF.BAT`.

### Phase 6: the X16's SD card

1. Pick the way (section 3).
2. Wire `sdcard.c` to it.
3. Flush writes so a power cut loses no more than the last sector written.
4. Write the script that makes a Pi card from the kernel, the ROM and the X16 card.

Done when: 6502DOS on the Pi lists the card, saves a file, and the file is there after a power
cycle.

### Phase 7: timing

1. Pace the emulator by the vertical sync, one emulated frame for each displayed frame.
2. Fall back to `host_micros` when the display is not at 60 Hz.
3. Log dropped frames.

Done when: a 10-minute run holds 100% speed and logs no dropped frame.

### Phase 8: sound

1. Read Circle's `34-sounddevices` and `12-pwmsound`.
2. Write `host_audio_write` over Circle's HDMI sound device.
3. Resample from 48,828 Hz to the device's rate, or run the device at the nearest rate it takes.
4. Add the analog jack as a choice.
5. Move ymfm and the mixer to a second core if phase 3 said so.

Done when: the 6502DOS bell and a YM2151 tune from the stock ROM play with no clicks.

### Phase 8a: VERA's drawing on core 2

Section 3 holds the design. Each step builds, and the kernel works as before until step 5.

1. In `core/video.c`, send every write to `video_ram` through one function. Nothing else changes.
2. Add the queue, the messages, core 2's copy of the state and `video_draw`, behind `X16BM_DRAW`.
   Build the PC version with `make DRAW=1`. It draws on the same thread.
3. Add `CHECK=1` to the PC build. After each frame, with the queue empty, it compares core 2's copy
   with core 0's: the video memory, the palette, the sprites, the layer registers and composer
   registers 0 to 7. The compare leaves out bit 7 of composer register 0, the field bit, which the
   drawing does not read. It logs the first address that differs.
4. On the Pi, move `start` out of `host_frame` into `host_draw_start`.
5. Run `video_draw` on core 2 in the Pi build with `DRAW=1`.
6. Fit the timing line to 80 characters. `vera` and `draw` are then core 2's times. A new number,
   `stall`, is core 0's wait for the queue.
7. Make `DRAW=1` the default of the Pi build, once the tests pass. `DRAW=0` turns it off.

The tests:

- `MUSIC` and `SOUND` run at 100% with `gaps` at 0.
- `SPRITES` and `MOUSE` look right.
- A program with raster effects and one that reads sprite collisions act the same as in `REF.BAT`.
- Shift+Ctrl+R works while a program draws.
- `SHUTDOWN` shows "Safe to turn off the Pi".

Done when: `MUSIC` holds 100% on the Pi 4 with `gaps` at 0, and `CHECK=1` logs no difference.

### Phase 9: gamepads and mouse

1. Map Circle's gamepad state to the SNES pad bits `joystick.c` shifts out.
2. Map Circle's mouse reports to the SMC mouse.

Done when: a USB pad and a USB mouse work in an X16 program that reads them.

### Phase 10: configuration and the real-time clock

1. Read `x16bm.txt` from the card: the ROM, the card, the speed, the sound output, the keyboard
   layout.
2. Give the emulated RTC a time. The Pi has no clock battery; choose between a saved time, an I2C
   clock chip, and a time typed at the X16.
3. Save the X16's NVRAM to the card.
4. Add a reset key and a small menu, if the user wants one (section 5, question 5).

Done when: a different ROM boots after an edit to `x16bm.txt`, with no rebuild.

### Phase 10a: files over the network

The boot menu's choice R receives files from the PC and writes them to the card, so a new kernel needs no
card moved. It runs before the core starts and takes no time from the X16.

1. The receiver, `host/circle/receive.cpp`, over Circle's TCP, and `SEND.BAT` on the PC. It uses the
   Ethernet port. Test it in QEMU.
2. The Pi's own Wi-Fi, through Circle's `addon/wlan`, when the card has a `wpa_supplicant.conf`. It joins
   WPA2 networks. The card needs `brcmfmac43455-sdio.bin`, `.txt` and `.clm_blob` in a folder `firmware`; the
   makefile in `addon/wlan/firmware` names their source. The user writes the network's name, its password and
   the country into `wpa_supplicant.conf` on the card. That file never goes into git. QEMU has no Wi-Fi, so
   only the Pi tests this step.
3. The way back to the menu from a running X16: Shift+Ctrl+Escape and the X16's hard reboot restart the Pi.
   `RESTART` sends the hard reboot, from BASIC and from 6502DOS.

Done when: `SEND.BAT` puts a new kernel on the Pi 4's card over Wi-Fi, and the Pi boots it.

### Phase 11: other Pi models

1. Build for each remaining model. Run phase 3's benchmark on each.
2. Fix what each needs.

Done when: each supported model has a measured speed in the README.

### Phase 12: release

1. Read the X16 ROM's licence and decide what the card image may hold.
2. Write the README: the boards, the card layout, the keys, the config file, the build.
3. Add the licence files and the upstream notices.
4. Make the release card image, on the user's word.

### After the first release

1. Add a network. Circle has TCP/IP in `lib/net`, with DHCP, DNS, NTP, HTTP and TFTP, and drives the Pi 4's
   Ethernet port. Its `addon/wlan` adds the Pi's own Wi-Fi, which needs firmware files and a
   `wpa_supplicant.conf` on the card. Phase 10a sends files to the card. First pick what else the network is
   for:
   - Set the X16's clock from an NTP server when the Pi starts. The Pi has no clock battery. Built, with `timezone=` and
     `summertime=` in `x16bm.txt`.
   - Let X16 programs go online. The core then needs an emulated network card. x16emu R49 has none.
     `docs/NETWORK.md` has the options, with x16net and the TexElec network card, and the steps of the one to pick.

   Circle's network tasks run on core 3. The X16's network card runs on core 0. `docs/HANDOFF.md` has the readings.

## 5. Open questions

| # | Question | Blocks |
|---|---|---|
| 1 | Buy a USB serial adapter, 3.3 V logic, for the Pi's UART? The user has none. Section 7 says what it is for. | Phase 2, softly |
| 3 | A menu like BMC64's, or a config file only? | Phase 10 |
| 4 | When to `git init`, and is the repo public? | Any commit |

Answered:

| Question | Answer |
|---|---|
| The X16's card | An image file, `6502DOS.IMG`. |
| The first target | The Pi 4. The user owns one. |
| The ROMs of the first release | Both: 6502DOS and the stock X16 ROM. The YM2151 is in scope. |
| A Linux build first | Done. `C:\dev\CmdrX16\X16RasPiEmulation` ships x16emu R49 on DietPi for the Pi 4 (section 7). |

## 6. Risks

| Risk | Found in | Answer |
|---|---|---|
| The Pi is too slow. No speed is measured yet. | Phase 3 | A second core for sound; a faster Pi; skip frames. |
| Circle's USB stack does not take the user's keyboard or pad. | Phases 5, 9 | Try another device; read Circle's device list. |
| Pi 4 and Pi 5 video needs more than Circle's frame buffer for a tear-free frame. | Phases 4, 11 | Start on a Pi 3. BMC64's display code does not build for a 64-bit Pi 4 (section 7). |
| The two copies of VERA's state differ, and a wrong picture shows with no message. | Phase 8a | `CHECK=1` on the PC compares them each frame. |
| Heavy drawing on core 2 takes longer than a frame, and core 0 waits for it at line 480. | Phase 8a | Read `stall`; make the line drawing faster. |
| A kept file drifts from upstream. | Each upstream release | Small marked changes; all host code outside `core/`. |
| A power cut corrupts the X16's card. | Phase 6 | Flush each write. |
| A fault shows nothing on screen and there is no serial port. | Phases 2 to 4 | A serial adapter; the activity LED; a log file on the card. |
| The TV shows black for 640 by 480. | Phase 4 | Output 1920 by 1080 or 1280 by 720 and scale (section 7). |

## 7. The Linux appliance, X16RasPiEmulation

`C:\dev\CmdrX16\X16RasPiEmulation` is the user's earlier project, MIT licence. It boots DietPi on
a Pi 4 into a patched x16emu R49 through SDL2 on KMSDRM. Its release v1.0.2 is verified on a Pi 4.
The facts below are read from its `RESUME.md`, `DOC/01`, `DOC/08` and `DOC/09`.

### What it measured

- The Pi 4 runs x16emu R49 with sound, a keyboard, a mouse and a gamepad. Its docs hold no speed
  percentage.
- Boot takes 11.05 s. The X16 is on screen 5.74 s after boot starts.
- The X16 has 2 MB of banked RAM with `-ram 2048`. The value is in KB.

### What bare metal gains over it

- Boot in 2 to 3 s, by its `DOC/09` estimate.
- One FAT32 partition holds everything. The ext4 root, the bind mount and the power-cut hardening
  go away.
- Frame timing with no operating system between the emulator and the display.

### Faults it met that stay on bare metal

Circle uses the same VideoCore firmware, so these three stay. Each failed with no message.

| Fault | Its fix under Linux | Here |
|---|---|---|
| The TV shows black for 640 by 480, a DMT mode. It shows 1920 by 1080 and 1280 by 720, CEA modes. | A forced EDID. | Phase 4 outputs a CEA mode and scales the X16's frame into it. 1920 by 1080 takes the frame at 2 times, 1280 by 960, with borders. |
| The TV is read as DVI, so HDMI carries no sound. | An EDID with the HDMI vendor block. | **Check** in phase 8 how Circle's HDMI sound decides this, and which `config.txt` line forces HDMI. |
| The firmware falls back to 640 by 480. | `hdmi_force_hotplug=1`, `hdmi_group=1`, `hdmi_mode=16` in `config.txt`. | Phase 2 puts the same three lines in `config.txt`. **Check** that the Pi 4 firmware honors them under Circle. |

### Its own verdict on bare metal

`DOC/09` advises against the port unless instant boot and low latency are the goal. It puts the
cost in the debugging, not the porting: its faults were found with `ssh`, `/sys` and `dmesg`, and
bare metal has a serial port and an LED.

### What carries over

| Item | Where | Use here |
|---|---|---|
| The key patch | `tools/x16emu-build/patches/0001-appliance-hotkeys.patch` | The same policy: no emulator command keys, reset on Shift+Ctrl+R, no host mouse cursor. Phase 1 step 6 drops the command keys. |
| The gamepad finding | `DOC/06` section 4.4 | R49 ignores a pad unless its port is enabled with `-joy1` to `-joy4`. Phase 9 enables the ports in the fixed configuration. |
| The RAM size | `RESUME.md` | The fixed configuration sets 2048 KB. |
| The ROM redistribution answer | Its commit "Close out the country code and the redistribution question" | Phase 12 reads it. |
| The card and display knowledge | `DOC/07`, `DOC/08` | Phases 4 and 6. |

### The leads it names

It names `Maverick-Shark/bmc64` as the BMC64 fork for the Pi 4 and Pi 5. It names
`CommanderCoder/raspberry-pi-sdl` and `paulwratt/raspberry-pi-sdl2` as SDL on Circle.

- **Read.** `CommanderCoder/raspberry-pi-sdl` and `paulwratt/raspberry-pi-sdl2` are the same repo
  at commit `e7079f4`. It holds SDL 2.0.3 on its own kernel with the USPi USB library. It does not
  use Circle. It builds with `arm-none-eabi`. Its kernel and SDL source name no BCM2836, BCM2837
  or BCM2711. The host layer of section 3 replaces SDL.
- **Read.** `Maverick-Shark/bmc64` branch `3.6` is commit `9820e93`, the same commit as
  `randyrossi/bmc64` branch `3.6`. The fork adds no Pi 4 code.
- **Read.** BMC64 3.6 builds every board, the Pi 4 included, as 32-bit code with `arm-none-eabi`
  GCC 7.3.1. `make_all.sh pi4` runs circle-stdlib's `./configure --raspberrypi=4` and compiles
  with `-march=armv8-a -mtune=cortex-a72 -marm`.
- **Read.** BMC64 draws in `fbl.cpp` through DispmanX layers from Circle's `addon/vc4`. Its CRT
  shader uses EGL and OpenGL ES 2 from the same addon. Its own sources hold no test of
  `RASPPI`.
- **Read.** Circle 51.1.1 builds `addon/vc4/interface` with `AARCH = 32` only. Its README lists
  OpenGL ES, OpenVG and EGL as not on the Raspberry Pi 4. BMC64's display code does not build for
  this project's 64-bit Pi 4 kernel.

### The serial adapter

The port works without one. Circle can log to the HDMI screen. A serial adapter is the only log
when the screen is black, which is the fault this project's history shows most. It costs a few
dollars. It must use 3.3 V logic; a 5 V adapter damages the Pi. Circle's samples also include
`38-bootloader`, `33-syslog` and the `webconsole` and `tftpfileserver` addons. **Check** in phase
2 whether one of them loads a kernel or carries the log over the Pi 4's Ethernet, which would
spare the card swaps.
