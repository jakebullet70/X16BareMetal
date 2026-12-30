# Handoff

The plan is `docs/PLAN.md`. This file holds the current state only.

## State

- The folder is set up. `core/` holds the copied x16-emulator files. The project code is `Makefile`
  and `stub/`.
- The folder is a git repo. `git log` gives the last commit. `.gitignore` names `upstream/` and `build/`.
- `upstream/Maverick-Shark_bmc64` is a shallow clone, read for PLAN section 7. It is 151 MB,
  checked out at branch `3.6`, commit `9820e93`.
- `payload/` holds 6502DOS 0.1.7 Beta 7: `6502DOS.ROM`, `6502DOS.IMG`, `LICENSE` and `NOTICE`, from its release zip
  `6502DOS-0.1.7-beta7-win.zip`. The ROM and `6502DOS.IMG` go together. On the PC, the ROM also starts with the `6502DOS.IMG` of 0.1.0
  Beta 2, which has no `NETSTAT` and `NETTIME`.
- `CARD.BAT` makes or updates the Pi's SD card with `tools/mkcard.py`: `CARD M:` for the Pi 4,
  `CARD M: -pi3` for the Pi 3B. `-timing` adds the `TIMING=1` kernel and boots it. It takes a
  removable FAT32 drive or a folder. It never writes a `6502DOS.IMG` that is on the card, and it reads
  every file back past the cache. The card's own screen mode, `hdmi_group` and `hdmi_mode`, goes into the
  new `config.txt`. It keeps a `config.txt` that differs as `config.bak`.
- `tools/mkrelease.py VERSION` makes the zip for the Pi 4. 0.1.0 Beta 3 is
  `build/release/X16BareMetal-0.1.0-beta3-pi4.zip`, 2,630,922 bytes. Its files go in the root of a FAT32 card. It holds 25 files: the Pi 4's boot files, the kernel,
  `config.txt`, `x16bm.txt`, 6502DOS, `INSTALL.TXT`, `LICENSE` and the folder `licenses`. The stock ROM and the
  Wi-Fi chip's files are not in it. The kernel is the one that runs on the Pi 4. The script
  stops when a file in `core/`, `host/` or `stub/` is newer than the kernel or not committed. `release/` holds
  `INSTALL.TXT`, the Plan 9 notice and the notice of the X16's network card. The release is at the
  tag `v0.1.0-beta3`, as a pre-release on GitHub, with this zip and `sd-tools-0.1.0-beta3.zip`. Beta 2 is at the tag
  `v0.1.0-beta2`, and Beta 1 at the tag `v0.1.0-beta1`.
  `INSTALL.TXT` and `sd-tools/SDTOOLS.TXT` name the version and the tag, so a new version needs both changed. The two scripts stop
  for a version that the texts do not name.
- The 8 GB card is the beta's test card: the zip's files and the stock ROM as `X16.ROM`. Its `config.txt` holds
  `hdmi_group=2` and `hdmi_mode=35` for the user's monitor. The release's mode, 1920 by 1080, starts on the
  Pi 4 and is squeezed there. It has `build/X16.IMG`, with `card.X16.ROM=X16.IMG` in its `x16bm.txt`, so the X16 has
  its own files and 6502DOS has `SD.IMG`. On the Pi 4 the picture in that mode is fine, and the X16 lists the files of
  `X16.IMG`. The card's `X16.IMG` has the label `X16 CARD`. `DIR` in
  6502DOS, Shift+Ctrl+Escape and the sound of `/X16BM/SOUND.PRG` pass too. The beta has no test left on the Pi 4.
- `tools/mkx16card.py` makes `build/X16.IMG`, the X16's own card. It downloads the standard card from GitHub and
  adds the nine programs of `samples/` in `/X16BM`. `-xfmgr ZIP` adds XFMGR2.
- The project is under the GPL-3.0, in `LICENSE`. `README.md` says how to install 0.1.0 Beta 3 from the releases page on
  GitHub.
- `tools/mksd.py` is a copy from `C:\dev\6502DOS\tools`. It differs in one thing: `make` takes the volume's `label`,
  `6502DOS` by default. `tools/mkx16card.py` gives `X16 CARD`. `VERANDA.IMG` has the default.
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
- QEMU 11.2.0 is in `C:\Program Files\qemu`. It has the machines `raspi3b` and `raspi4b`.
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
- `build/wlan` holds the Pi 4's Wi-Fi files: `brcmfmac43455-sdio.bin`, `.txt` and `.clm_blob`, 548,728, 2,074
  and 2,676 bytes. They are from `github.com/RPi-Distro/firmware-nonfree`, the commit
  `c9d3ae6584ab79d19a4f94ccf701e888f9f87a53` that Circle's `addon/wlan/firmware/Makefile` names, and have the
  hashes GitHub lists. They go in the folder `firmware` in the card's root. `wpa_supplicant.conf` there is a
  form for the card's root: the user fills in the country, the network's name and its password on the card.
  `CARD.BAT` copies none of the four.
- `build/card02` holds a Pi 4 card for `02-screenpixel`: the firmware, the arm stub, the kernel and
  `host/circle/config.txt`. Each card folder's files go in the root of a FAT32 card.
- `build/card` holds a Pi 4 card: the Pi 4 boot files, `LICENCE.broadcom`, the arm stub,
  `host/circle/config.txt`, `build/circle/kernel8-rpi4.img`, `build/circle-noym/kernel8-rpi4.img`
  as `kernel8-rpi4-noym.img`, and `payload/6502DOS.ROM` and `payload/6502DOS.IMG`. `config.txt` boots
  `kernel8-rpi4.img`; a commented line in it names `kernel8-rpi4-noym.img`.
- `build/card3` holds a Pi 3B card: the Pi 3B boot files, `LICENCE.broadcom`,
  `host/circle/config-pi3.txt` as `config.txt`, `build/circle-pi3/kernel8.img`,
  `build/circle-pi3-noym/kernel8.img` as `kernel8-noym.img`, and `payload/6502DOS.ROM` and
  `payload/6502DOS.IMG`. `config.txt` boots `kernel8.img`; a commented line in it names
  `kernel8-noym.img`.
- `host/circle/` holds the Pi kernel: `Makefile`, `main.cpp`, `kernel.h`, `kernel.cpp` and the
  card's `config.txt`, and `config-pi3.txt` for the Pi 3B. The kernel first builds a
  `CCPUThrottle` at `CPUSpeedMaximum`: Circle otherwise leaves the CPU at its lowest clock, 600
  MHz on the Pi 3B. The kernel does not call its `Update`, so it does not throttle on the SoC's
  temperature. The kernel logs the CPU clock and its maximum in MHz. It starts Circle's screen,
  serial port, logger, interrupts, timer, EMMC and a `CConsole`. `CLogTee` writes each log line to
  the screen and the serial port. It logs the name of a device that fails to start. The `CConsole` reads the serial port and writes to
  `CLogTee`; `CGlueStdioInit` gives it newlib's stdin, stdout and stderr. The kernel mounts `SD:`
  with FatFs, reads the ROM that `x16bm.txt` names through newlib's `fopen` and logs the byte count. It then
  calls `x16_main`, logs the value it returns, and halts.
- The core's defaults open `6502DOS.ROM` and `6502DOS.IMG`. FatFs takes a path with no drive on `SD:`.
- `host/circle/clock.cpp` implements `host_micros` over `CTimer::GetClockTicks64`, Circle's 1 MHz
  system timer, and `host_delay` as a spin on the same timer. `host/circle/files.cpp` implements
  the `host_file_*` calls over newlib's `FILE`, and `access` over `stat`. `host/circle/log.cpp`
  implements `host_log` through `CLogger`, from the source name `x16`, and `host_title` as
  `host_log`. The core sets the title every 5 s; with `-warp` it holds the speed as a percentage of
  8 MHz. circle-newlib's `lseek` takes an `int`, so a file past 2 GB cannot be seeked to its end.
- `host/circle/settings.cpp` reads `x16bm.txt` on the card, one `name=value` a line. `rom=` names the ROM
  file to boot. Without the file, or when the ROM does not open, the X16 boots `6502DOS.ROM`. `card=` names the
  image file that is the X16's card. Without it, or when the image does not open, the X16 uses `6502DOS.IMG`. The
  kernel passes it to the core as `-sdcard` and logs its name. `sound=` is `hdmi` or `jack`, and `hdmi` without
  it. The kernel passes it to the core as `-sound`. An unknown name, and a value that does not fit, is logged. `host/circle/x16bm.txt` is the copy for a new card. `CARD.BAT` never writes over
  the one on a card. The log goes to the serial port only once the first frame shows.
- `host/circle/receive.cpp` is the choice R at power on. It starts Circle's scheduler and TCP/IP, gets an
  address by DHCP under the name `x16bm`, shows it, and takes files on TCP port 6502. It uses the Pi's own
  Wi-Fi when the card has a `wpa_supplicant.conf`, else the Ethernet port. The Wi-Fi is Circle's `addon/wlan`
  with its WPA supplicant. It joins WPA2 networks, on 2.4 and 5 GHz, and logs each try to the screen. A
  `.conf` file without a country code, and a code that the chip refuses, each show what to change. The
  QEMU kernels leave it out: there the SD card is on the Wi-Fi chip's controller. A file goes to
  `RECEIVE.TMP` in the card's root, is read back and compared with the PC's CRC-32, and then gets its name.
  The file it replaces stays with `.bak` after its name, one generation. Escape restarts the Pi, but not while a file arrives. The only way out of this mode is a
  restart. With two or more `.ROM` files on the card, R is in the boot menu. With one, the Pi shows "Press R to
  receive files from the PC", waits 3 seconds and boots. Anyone on the network
  can send files while the mode is on. Without R, the scheduler and the network do not start.
- **Trap.** A kernel whose `_end` is past `0x480000` stops before it has a screen. The limit is
  `KERNEL_MAX_SIZE`, 4 MB, in Circle's `Config.mk`. The largest kernels, with `TIMING=1`, end at `0x40A438`.
- `SEND.BAT ADDRESS FILE...` sends files to that mode with `tools/send.py`. They go to the card's root under
  their own names. The Pi restarts after the last one. It does not send a `6502DOS.IMG`: the one on the card holds
  the user's files. The PC opens the connection, so the Windows firewall needs no rule. TFTP answers from
  another port, which the firewall blocks.
- **Trap.** QEMU's network adapter, `-netdev user,id=n0,hostfwd=tcp:127.0.0.1:6502-:6502 -device
  usb-net,netdev=n0`, sends the kernel's frames and loses the ones it should receive: DHCP gets no answer.
  QEMU retries an empty bulk read by itself, after Circle has ended it. Circle's `doc/qemu.txt` names a patch
  for QEMU. Without it, a test kernel needs two changes in Circle's `lib/usb`: `SetCompleteOnNAK` in
  `usbrequest.cpp` does nothing, and `TransactionComplete` in `dwhcixferstagedata.cpp` clears the NAK bit when
  the transfer is complete. The project's libraries do not have them. `tools/qemunet.py build` makes such a kernel.
- **Trap.** With `restrict=on` in `-netdev user`, QEMU's DHCP answer names no gateway, and Circle does not take the address.
- **Trap.** Circle's `CSocket::Accept` returns 0 for a connection that the other side has closed by then, and never closes it. The
  connection stays in memory. `tools/send.py` waits for an answer before it closes, so R does not meet this.
- `build/rom/X16.ROM`, not in git, is the stock ROM of x16emu R49, 262,144 bytes. `CARD.BAT` puts it on
  the card when it is there. PLAN phase 12 decides whether a release may hold it.
- `host/circle/datetime.cpp` keeps the X16's clock in `CLOCK.TXT` on the card, as in
  `2026-12-23 08:30:00`. The kernel sets Circle's clock from it before the core runs, and the core's
  `rtc_init` reads that. Without a valid file the clock starts at 2026-01-01. It is saved 1 s after the
  X16 sets it, every 10 minutes, and at a shutdown. The time the Pi is off is lost, and up to 10
  minutes more after a power cut. The file is 512 bytes, written in place. A shorter one, edited on
  the PC, works too. Circle's own clock is not set again when the X16 sets its clock.
- With `network=on` the Pi sets the X16's clock from `pool.ntp.org`, once after each start.
  - `CTimeTask` in `host/circle/online.cpp` asks on core 3 when the Pi has an address, and every 60 s until it has an answer. Then
    it ends. `NetworkTime` gives the time from then on, for any core.
  - `ClockPoll` sets the X16's clock with `rtc_set` in `core/rtc.c`, and Circle's clock, both in local time. It saves `CLOCK.TXT`.
    A `DATE` or `TIME` at the X16 after that stays until the next start.
  - `host/circle/zone.cpp` works out the local time from `timezone=` and `summertime=` in `x16bm.txt`. It calls nothing of Circle, so
    it compiles on the PC too. A value that it does not take gives a line in the log, and the setting stays at `+0` or `off`.
  - The emulated network card answers `ATI7` with the time, as in `12/29/2026 3:05:09pm utc+2`, Zimodem's default format. Without a
    time it is 1970. The PC build gives the PC's time. `NETTIME` of 6502DOS reads it.
  - Tests: `zone.cpp` gives what Python gives for 113,652 times of 2026 to 2099, in 9 time zones with `eu`, `us` and `off`, and
    refuses 16 wrong values. In QEMU, over its network, the clock is right to 1 s in `+2`, `-5:30`, `+10` and without a zone, for
    6502DOS and for `DA$` and `TI$` of the stock ROM. A Pi without a network keeps its time. The three runs of
    `tools/qemunet.py` pass. The clock passes on the Pi 4 over Wi-Fi, by the user's report.
  - The images are 1,485,152 (Pi 4), 1,490,304 (Pi 4, `TIMING=1`), 1,457,328 (Pi 3B) and 1,003,504 (QEMU, `tools/qemunet.py`) bytes.
    The Pi 4 and PC builds took 19.1 s and 17.2 s side by side, and the `TIMING=1` and Pi 3B builds 11.8 s and 13.2 s.
- The kernel starts the core with `-nvram NVRAM.BIN`, so the X16's 64 bytes of NVRAM are on the card.
  The core writes the file after a frame in which the X16 changed them. 6502DOS does not use the
  NVRAM. Without the file the bytes start at 0.
- `host_file_write` on the Pi calls `fflush` after each write. The core writes `6502DOS.IMG` in whole,
  aligned sectors, and FatFs passes such a sector straight to the card. `6502DOS.IMG` stays open until
  power-off. Its size does not change, so its directory entry needs no update.
- `host/circle/keymap.cpp` holds `KeyNumber`, which gives the X16 key number for a USB HID usage
  code, or 0 for a key the X16 lacks. A modifier's usage is `USAGE_MODIFIERS`, 0xE0, plus its bit
  number in the report's modifier byte. The table matches `host/sdl/keymap.c` for all 256 codes.
- `host/circle/input.cpp` holds `host_poll`. Circle passes each keyboard report to `key_report` in
  interrupt context, which queues it, up to 32 reports. A full queue drops its oldest report.
  `host_poll` compares each report with the last and calls `handle_keyboard` for each key that
  changed: modifiers, then keys up, then keys down. It calls `UpdatePlugAndPlay` first, and sets
  `key_report` on `ukbd1` each time that call returns true. The kernel starts USB last. A USB
  failure logs "Cannot start USB", and the X16 runs with no keyboard.
- `host_poll` repeats a held key: the first repeat after 250 ms, then one each 33.3 ms, at most one
  a call. These are the rates of the reference PC's Windows settings. The last key down repeats
  until it goes up or another key goes down. Modifiers do not repeat. When the keyboard is
  unplugged, every key goes up.
- `host_poll` passes a USB mouse to the core: the buttons left, right and middle, the movement and
  the wheel. Circle passes each report to `mouse_report` in interrupt context, which adds up the
  movement. `host_poll` sends the sum as one packet a frame. A mouse can come and go at any time;
  one that goes lets go of its buttons. Only the first mouse, `mouse1`, counts.
- `host/circle/joystick.cpp` gives the USB gamepads to the core. Circle's `upad1` is port 1 and `upad2` is
  port 2. A pad can come and go at any time. Circle passes each report to `pad_report` in interrupt
  context, which keeps the buttons that are down, and `host_poll` passes them on once a frame. Circle
  names the buttons of the PS3, PS4, Switch Pro, Xbox and some 8BitDo pads. They go by place: the lowest
  of the four on an Xbox pad is the X16's B. On the Switch Pro they go by letter. On any other pad Circle
  gives numbers, and the table `numbered` holds their order by USB vendor and product. A pad with no row there
  gets the most common order in SDL's list. The hat and the left stick both work as the D-pad. On the PC
  the stick does nothing.
- **Trap.** Circle makes a mouse of a PS4 pad's touchpad. When it is found first it is `mouse1`, and a real
  mouse does nothing. `CUSBGamePadPS4Device::DisableTouchpad`, called before USB starts, turns it off. The
  kernel does not call it.
- Circle asks an Xbox 360 pad for 14 bytes. By the length in its header the report has 20. In QEMU such a
  pad's buttons do nothing. On a Pi that is not known.
- **Trap.** In QEMU the kernel stops when a USB device is unplugged, a keyboard as well as a pad: "assertion
  failed: pStageData != 0" in Circle's `dwhcidevice.cpp`, the driver for the Pi 3 and older. The Pi 4 uses
  another driver.
- Shift+Ctrl+R resets the X16. `host_poll` calls the core's `machine_reset` when R goes down with a
  Shift and a Ctrl held, and does not send the R. A held R resets once. `POKE $9FB7,1` turns the
  reset key off. After a power off the core has ended, so the key does nothing. On the PC,
  `host/sdl/events.c` handles it.
- **Trap.** `$9FB7` is also the scratch register of a UART at `$9FB0`. A program that looks for a network card
  writes `$55` there, as Veranda's `ser_at` does from About this X16, Term and the internet programs. `emu_write` in
  `core/memory.c` takes only 0 and 1 there. A reset of the X16 does not change the switch.
- Shift+Ctrl+Escape restarts the Pi, which shows the boot menu again. `host_poll` returns false, the core
  closes `6502DOS.IMG` and returns, and `CKernel::Run` saves the clock and calls `reboot`. A write that the X16 has
  not finished stays unfinished on its card. `POKE $9FB7,1` turns this key off too. The PC has no such key.
  After a power off, `finish` in `kernel.cpp` waits in `InputWaitRestart` for the key and restarts the Pi. The
  switch at `$9FB7` does not count there.
- The X16's hard reboot, `I2CPOKE $42,1,1`, does the same through `host_reboot`, which `smc.c` calls. On the
  PC `host_reboot` returns false, and the X16 resets. The stock ROM and 6502DOS do not send that command.
- `host/circle/stubs.cpp` holds the other `host_*` calls. `host_ask_reset` logs its message and
  returns false. The rest do nothing. `host_start` and `host_init` return true.
- `host/circle/audio.cpp` holds the audio calls, over Circle's `CHDMISoundBaseDevice` at 48,000 Hz or, with
  `sound=jack`, its `CPWMSoundBaseDevice` at the X16's 48,828 Hz. The core resamples to the HDMI rate. At the
  jack's rate it resamples only the YM2151. The jack has 2,560 levels on the Pi 4, about 11 bits. A ring of 2,048 stereo samples lies between `host_audio_write` and
  `GetChunk`, which runs in an interrupt on core 0 every 8 ms. The ring plays silence until it is
  half full, and again after it runs dry. When it overflows, the oldest samples go. Without HDMI
  sound the X16 runs silent. `hdmi_drive=2` in both config files picks HDMI mode, which the driver
  needs. The kernel links `lib/sound/libsound.a`. `host_audio_open` calls `host_draw_start` before it
  starts the driver.
- **Trap.** Circle's HDMI and jack drivers tell their two chunks apart by counting interrupts. When core 0 keeps
  interrupts off for longer than 8 ms, one can get lost. From then on `GetChunk` fills the chunk that is
  playing, and the sound has a quiet buzz, 125 times a second, until the Pi restarts. A write to Circle's
  screen device keeps interrupts off, so do not write to it once the sound runs.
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
- Each of the three circle-stdlib copies is configured with `-o ARM_ALLOW_MULTI_CORE -o DEPTH=32`
  after the options above. newlib, Circle, the addons and the kernel all compile with both.
- **Trap.** Set `ARM_ALLOW_MULTI_CORE` through `configure`, never in `Config.mk` alone. It changes
  the size of `CSpinLock`, and newlib's file table holds two. A newlib built without it disagrees
  with `libcircle.a`. `DEPTH` is compiled into `libcircle.a` too.
- **Trap.** Circle fills its one buffer for firmware property calls before it takes the lock. Two
  cores that make such calls at the same time spoil each other's. From the X16's first frame, only
  core 1 makes them. `CCPUThrottle` and most of `CBcmFrameBuffer` make them.
- Core 0 runs the X16 and takes every interrupt. Core 1 runs `VideoRun` in
  `host/circle/video.cpp`. Cores 2 and 3 sleep. `CCores` in `kernel.h` starts them, last in
  `CKernel::Initialize`.
- `host_frame` draws into one of three pictures on core 0, swaps it with the spare picture and
  returns. `VideoRun` takes the spare picture, copies it to a hidden buffer, waits for the vertical
  sync and shows the buffer. `VideoStatus` leaves its text for core 1 to draw. The code on core 1
  does not call newlib.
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
  `6502DOS.ROM` and a copy of `payload/6502DOS.IMG`, with
  `--clusters 66000`, padded to 64 MB. QEMU takes an SD image only in a power-of-2 size. FatFs
  reads `mksd.py`'s default 6016 clusters as FAT16 and does not mount it.
- `build/VERANDA.IMG` is an X16 card with Veranda 1.1.1, a graphical desktop that runs under the stock ROM:
  `tools/mksd.py build/veranda-card build/VERANDA.IMG --clusters 127006`. It is 67,108,864 bytes, with 57 MB free.
  `build/veranda-card` holds the 162 files of the release's two zips, the card and the Shop programs. The zips are
  in `C:\dev\veranda-release`, and the source is in `C:\dev\veranda`. No card script copies the image.
- **Trap.** Use QEMU 11.2.0 or later. In 11.0.91 a core can sleep through a `SendEvent`. The X16 then stands still, in `stall`, until
  something wakes the core, such as a `screendump` in QEMU's monitor. QEMU's commit `8def1f30d5` of 2026-11-02 mends it. A test program
  with two cores lost 248 of 168,453 wake-ups in 11.0.91 and none of 847,129 in 11.2.0. The Pi does not have this fault.
- With `network=on`, QEMU 11.0.91 ended by itself with `0xC0000005` in 2 of 25 starts, 6 s to 10 s after power on. The cause is not
  known. QEMU 11.2.0 did not in 55 starts.
- **Trap.** In QEMU 11.2.0 the Pi gets no address over `-device usb-net` with the project's libraries. It sends its DHCP requests, and QEMU's answers do not reach
  it. Circle's `doc/qemu.txt` names the patch that QEMU needs. R in the boot menu fails the same way there.
  The kernel of `tools/qemunet.py` gets one.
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
- `CUSBHCIDevice` is `CDWHCIDevice` on the Pi 3B and `CXHCIDevice` on the Pi 4. Built with its
  plug-and-play flag `TRUE`, it finds devices only when `UpdatePlugAndPlay` runs; that call must
  come from task level, and its first call always returns true. A keyboard is the device named
  `ukbd1`, a `CUSBKeyboardDevice`, found through `CDeviceNameService::GetDevice`.
  `RegisterRemovedHandler` names a call made when it is unplugged.
- `RegisterKeyStatusHandlerRaw` takes a call that gets each 8-byte boot report: the modifier byte
  and the 6 key bytes. Each key byte is a USB HID usage code or 0. With the mixed-mode flag
  `FALSE`, Circle's own key translation and its LED update are off. The call is made from the
  USB completion routine, in interrupt context.
- The raw call gets the whole report, not the change. A key down or up is found by comparing the
  report with the last one, as Circle's cooked mode does in `ReportHandler`. The modifier bits,
  from `usbhid.h`, are left Ctrl, left Shift, left Alt, left GUI, right Ctrl, right Shift, right
  Alt and right GUI, from bit 0.
- `SetLEDs` sets the keyboard's LEDs from a byte of `LED_NUM_LOCK`, `LED_CAPS_LOCK` and
  `LED_SCROLL_LOCK`. It must not be called in interrupt context.
- `host/sdl/keymap.c` maps an SDL scancode to an X16 key number. SDL's scancodes are the USB HID
  usage codes, so its cases carry over to a table indexed by usage code.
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
  `keyboard.c`, `main.c`, `memory.c`, `netcard.c`, `rtc.c`, `sdcard.c`, `smc.c`, `timing.c`, `vera_pcm.c`,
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
  `host_init`, `host_shutdown`, `host_draw_start`, `host_frame`, `host_mouse_grab`, `host_cursor`, `host_title`,
  `host_ask_reset`, `host_joystick_count`, `host_joystick_open`, `host_joystick_close`,
  `host_poll`, `host_reboot`, `host_micros`, `host_delay`,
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
- `video.c` calls `host_init` in `video_init`, `host_draw_start`, `host_frame` and then `host_poll` in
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
- `main.c` starts from a fixed configuration: the ROM `6502DOS.ROM` and the card `6502DOS.IMG`, both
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
| X16BareMetal kernel, Pi 4, clean, vsync lock | In `host/circle`, `make clean`, then `make -j16` | 8.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, vsync lock | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 7.6 s |
| X16BareMetal kernel, Pi 3B, clean, vsync lock | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, vsync lock, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.9 s |
| X16BareMetal kernel, Pi 3B, clean, vsync lock, no YM2151 | In `host/circle`, `make clean PI3=1 NOYM=1`, then `make -j16 PI3=1 NOYM=1` | 8.4 s |
| X16BareMetal kernel, Pi 4, clean, status line | In `host/circle`, `make clean`, then `make -j16` | 8.6 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, status line | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.5 s |
| X16BareMetal kernel, Pi 3B, clean, status line | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.3 s |
| X16BareMetal kernel, Pi 4, clean, status line, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.4 s |
| X16BareMetal kernel, Pi 3B, clean, status line, no YM2151 | In `host/circle`, `make clean PI3=1 NOYM=1`, then `make -j16 PI3=1 NOYM=1` | 8.2 s |
| X16BareMetal kernel, Pi 4, clean, key table | In `host/circle`, `make clean`, then `make -j16` | 8.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, key table | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.7 s |
| X16BareMetal kernel, Pi 3B, clean, key table | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, USB keyboard | In `host/circle`, `make clean`, then `make -j16` | 8.7 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, USB keyboard | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.6 s |
| X16BareMetal kernel, Pi 3B, clean, USB keyboard | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.8 s |
| X16BareMetal kernel, Pi 4, clean, key repeat | In `host/circle`, `make clean`, then `make -j16` | 9.4 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, key repeat | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.7 s |
| X16BareMetal kernel, Pi 3B, clean, key repeat | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.6 s |
| X16BareMetal kernel, Pi 4, clean, key repeat, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, write flush | In `host/circle`, `make clean`, then `make -j16` | 8.9 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, write flush | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.9 s |
| X16BareMetal kernel, Pi 3B, clean, write flush | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.8 s |
| X16BareMetal kernel, Pi 4, clean, write flush, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, with `X16BM_TIMING` in the source | In `host/circle`, `make clean`, then `make -j16` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, frame timing | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, firmware scaling | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, firmware scaling | In `host/circle`, `make clean`, then `make -j16` | 8.8 s |
| X16BareMetal kernel, Pi 4, clean, firmware scaling, no YM2151 | In `host/circle`, `make clean NOYM=1`, then `make -j16 NOYM=1` | 8.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, firmware scaling | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.8 s |
| X16BareMetal kernel, Pi 3B, clean, firmware scaling | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.7 s |
| X16BareMetal kernel, Pi 4, clean, frame timing with the CPU clock | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.7 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, background copy | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.8 s |
| X16BareMetal kernel, Pi 4, clean, background copy | In `host/circle`, `make clean`, then `make -j16` | 8.7 s |
| circle-stdlib `configure`, Pi 4, multi-core | In `upstream/circle-stdlib`, `bash ../../tools/csconf.sh -r 4 -p aarch64-none-elf- -o ARM_ALLOW_MULTI_CORE -o DEPTH=32` | 23.4 s |
| circle-stdlib, newlib, Circle and addons, Pi 4, multi-core | In `upstream/circle-stdlib`, `make clean` (22.7 s), then `make -j16 MAKEINFO=true` | 237.6 s |
| circle-stdlib, newlib, Circle and addons, Pi 3B and QEMU side by side, multi-core | In each copy, `make clean` (25 s), then `make -j8 MAKEINFO=true` | 273.6 s and 279.2 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, display on core 1 | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.3 s |
| X16BareMetal kernel, Pi 4, clean, display on core 1 | In `host/circle`, `make clean`, then `make -j16` | 8.2 s |
| X16BareMetal kernel, Pi 3B, clean, display on core 1 | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.8 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, display on core 1 | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, no YM2151, display on core 1 | In `host/circle`, `make clean NOYM=1 TIMING=1`, then `make -j16 NOYM=1 TIMING=1` | 8.5 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, HDMI sound | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 13.8 s, the first build of the day |
| X16BareMetal kernel, Pi 4, clean, HDMI sound | In `host/circle`, `make clean`, then `make -j16` | 8.7 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, safe to turn off line | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.5 s |
| X16BareMetal kernel, Pi 4, clean, safe to turn off line | In `host/circle`, `make clean`, then `make -j16` | 8.4 s |
| X16BareMetal kernel, Pi 3B, clean, HDMI sound | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.7 s |
| X16BareMetal kernel, Pi 3 QEMU, clean, HDMI sound | In `host/circle`, `make clean QEMU=1`, then `make -j16 QEMU=1` | 8.9 s |
| X16BareMetal kernel, Pi 4, clean, frame timing, reset key | In `host/circle`, `make clean TIMING=1`, then `make -j16 TIMING=1` | 8.7 s |
| X16BareMetal kernel, Pi 4, clean, reset key | In `host/circle`, `make clean`, then `make -j16` | 8.5 s |
| X16BareMetal kernel, Pi 3B, clean, reset key | In `host/circle`, `make clean PI3=1`, then `make -j16 PI3=1` | 8.5 s |
| X16BareMetal kernel, Pi 4, clean, USB mouse | In `host/circle`, `make clean`, then `make -j16`; the same with `TIMING=1` | 8.6 s; 8.8 s |
| X16BareMetal kernels, Pi 4 and Pi 4 with frame timing, clean, side by side, NVRAM file | Both at once, each with `make -j8` | 11.7 s for both |
| X16BareMetal kernels, Pi 4, Pi 4 with frame timing, Pi 3B and QEMU, and `build/x16bm.exe`, clean, side by side, timing split | All five at once, each with `make -j3` | 19.2 s for all |
| X16BareMetal kernels, Pi 4, Pi 4 with frame timing, Pi 3B and QEMU, clean, side by side, settings file | All four at once, each with `make -j4` | 16.9 s for all |
| X16BareMetal kernels, Pi 4 and Pi 4 with frame timing, clean, side by side, status line height | Both at once, each with `make -j8`, with both `make clean` | 13.6 s for both |
| X16BareMetal kernels, Pi 4 and Pi 4 with frame timing, clean, and `build/x16bm.exe`, 1 object recompiled, side by side, `vram_write` | All three at once, the kernels with `make -j5` and the PC build with `make -j6`, with both `make clean` | 14.2 s for all |
| X16BareMetal kernels, Pi 4 and Pi 4 with frame timing, clean, `build/x16bm.exe`, partial, and `build/x16bm-draw.exe`, clean, side by side, draw queue | All four at once, the `DRAW=1` build with `make -j6` and the others with `make -j4`, with both `make clean` | 18.1 s for all |
| X16BareMetal kernels, Pi 4 and Pi 4 with frame timing, clean, `build/x16bm.exe` and `build/x16bm-draw.exe`, partial, and `build/x16bm-check.exe`, clean, side by side, draw check | All five at once, the `CHECK=1` build with `make -j4` and the others with `make -j3`, with both `make clean` | 17.3 s for all |
| The same five builds, `host_draw_start` | The same | 19.3 s for all |
| The same five builds, sprite address wrap | The same | 16.8 s for all |
| X16BareMetal kernels, clean, side by side, step 5: Pi 4, `TIMING=1`, `DRAW=1`, `DRAW=1 TIMING=1`, QEMU `DRAW=1`, QEMU `DRAW=1 TIMING=1` and Pi 3B `DRAW=1`; and the three PC builds, partial, one after the other | All at once, each with `make -j3`, with `make clean` for the kernels | 32.3 s for all |
| The same ten builds, step 6 | The same | 45.0 s for all |
| X16BareMetal kernels, clean, side by side, step 7: Pi 4 with and without `DRAW=0`, `TIMING=1` and `NOYM=1`, except `DRAW=0` with `NOYM=1`; Pi 3B and QEMU with and without `NOYM=1` | All ten at once, each with `make -j2`, with `make clean` | 40.6 s for all |
| The same ten builds, display set up before the sound | The same | 41.5 s for all |
| X16BareMetal kernels, Pi 4 and QEMU, clean, side by side, gamepads | Both at once, each with `make -j6`, with both `make clean` | 15.0 s for both |
| The same ten builds, gamepads | As for step 7 | 43.0 s for all |
| The same ten builds, files over the network | As for step 7 | 43.4 s for all |
| The same ten builds, Wi-Fi | As for step 7 | 41.4 s for all |
| The same ten builds, restart key | As for step 7 | 44.9 s for all |
| The same ten builds, country message | As for step 7 | 41.7 s for all |
| The same ten builds, hard reboot | As for step 7 | 40.3 s for all |
| The same ten builds, `card=` | As for step 7 | 43.9 s for all |
| The same ten builds, `sound=` | As for step 7 | 55.8 s for all, the first build of the day |
| The same ten builds, restart message | As for step 7 | 42.5 s for all |
| The same ten builds, `speed=` | As for step 7 | 44.1 s for all |
| `build/x16bm.exe`, `build/x16bm-draw.exe` and `build/x16bm-check.exe`, partial, one after the other, hard reboot | `make -j8` for each | 21.9 s for all |
| The same ten builds, restart key fixes | As for step 7 | 46.7 s for all |
| The three PC builds, partial, one after the other, `$9FB7` fix | `make -j8` for each | 27.0 s for all |
| The same ten builds, a card for each ROM | As for step 7 | 44.2 s for all |
| The same ten builds, `keyboard=` | As for step 7 | 42.8 s for all |
| The same ten builds, big files over Wi-Fi | As for step 7 | 42.3 s for all |
| The same ten builds, read-ahead | As for step 7 | 43.0 s for all |
| The same ten builds, `audio_step` | As for step 7 | 44.1 s for all |
| The three PC builds, partial, one after the other, `audio_step` | `make -j8` for each | 19.0 s for all |
| The same ten builds, `i2c_step` once an instruction, with three test runs beside them | As for step 7 | 47.0 s for all |
| The three PC builds, partial, one after the other, `i2c_step` once an instruction | `make -j8` for each | 18.3 s for all |
| The same ten builds, `video_step`, with five other builds beside them | As for step 7 | 67.4 s for all |
| The three PC builds, partial, one after the other, `video_step` | `make -j8` for each | 18.5 s for all |
| The same ten builds, `vera_spi_step`, with test runs beside them | As for step 7 | 71.8 s for all |
| The three PC builds, partial, one after the other, `vera_spi_step`, with two test builds beside them | `make -j8` for each | 23.4 s for all |
| The same ten builds, `-abufs 16` | As for step 7 | 45.0 s for all |
| The same ten builds, R with one ROM | As for step 7 | 62.4 s for all |
| The same ten builds, `drop.cpp`, with two agents at work beside them | As for step 7 | 49.3 s to 65.1 s for all |
| Kernels of the branch `network`, clean, side by side: Pi 4, Pi 4 `TIMING=1`, Pi 3B and QEMU `TIMING=1`, the first in a new folder | All four at once, each with `make -j4` | 37.8 s for all |
| `build/x16bm.exe`, and the kernels Pi 4 `TIMING=1` and Pi 3B, side by side, `netcard.c`, all in new folders | `make -j6` for the PC and `make -j5` for each kernel | 24.7 s for all |
| The same three, `netcard.c` only | The same | 11.1 s for all |
| The same four, `video.cpp` only | The same, without `make clean` | 5.8 s for all |
| Kernels of the branch `network`, side by side: Pi 4 in a new folder, and Pi 4 `TIMING=1`, Pi 3B and the one for `tools/qemunet.py`, partial, `net_socket.cpp`, with a video conversion at 100% CPU load beside them | All four at once, each `make` with `-j4`, and `tools/qemunet.py build` | 69.4 s for all |
| The same four kernels and `build/x16bm.exe`, with `main` merged in, 5 builds side by side with `-j3` | The commands above, side by side | 33.3 s for all, with emulator tests at 100% CPU load beside them |
| `main` with the network, side by side: the kernels Pi 4, Pi 4 `TIMING=1`, Pi 3B and QEMU, and `build/x16bm.exe` | All five at once, each `make` with `-j3` | 31.0 s for all |
| X16BareMetal kernel, Pi 4, and `build/x16bm.exe`, side by side, `via.c` only | Both at once, each `make` with `-j8` | 11.6 s and 15.9 s |
| The kernel for the network test in QEMU | `python tools/qemunet.py build` | 11.3 s the first time, 1.7 s after |
| The network test in QEMU, its three runs side by side | `python tools/qemunet.py test` | 53.7 s |
| The drop folders' 17 tests in QEMU, eight side by side | `python -B build/drop-test/drop2_test.py` | 70.6 s |
| The release zip, with its `6502DOS.IMG` of 64 MB | `python tools/mkrelease.py VERSION` | 3.6 s |
| `build/VERANDA.IMG`, 162 files | The `mksd.py` command above | 0.4 s |
| `build/X16.IMG`, 4,601 files, with its folder | `git archive`, then the `mksd.py` command in "Resume here" | 38.1 s |
| `build/X16.IMG`, 4,610 files, with a download of 126 MB | `tools/mkx16card.py -xfmgr ZIP` | 54.7 s |
| `build/X16.IMG`, 4,610 files, without the download | `tools/mkx16card.py -xfmgr ZIP -zip build/sdcard-main.zip` | 37.4 s |
| `X16.IMG` copied to the 8 GB card and read back | A Python copy in 4 MB pieces | 27.7 s and 16.6 s |
| An X16 card with Veranda, 4,766 files, with a download of 2.5 MB | `tools/mkx16card.py IMAGE -xfmgr ZIP -zip ZIP`, answer y | 43.3 s |
| `sd-tools`, all 22 tests, some side by side | `python -B sd-tools/tests.py` | 48.3 s to 51.1 s, and 52.1 s to 57.9 s with `-exe`, or 72.3 s with an agent at work beside it |
| `sd-tools`, `SDTOOLS.EXE` and the zip | `python -B sd-tools/mkzip.py 0.1.0-beta3` | 17.9 s to 21.4 s, 28.7 s to 34.7 s the first time after a start of the PC, 53.4 s with four emulators beside it, and 3.4 s when only the texts change |
| `sd-tools`, a 512 MB card with everything, 5,125 files, with 4.2 MB of downloads | `sdtools.py FULL.IMG -card -veranda -xfmgr -gpc -tests` | 8.9 s |
| X16MetalCircle `v104`, Pi 4, the first time, with newlib and Circle | `local/build4.sh` in the clone | 403 s |

## Open questions and to-do

**The speed to use is 8 MHz**, a real X16's speed and the default of `speed=`. 10 MHz stays as an option.

**To do: `sd-tools`, for 0.1.0 Beta 2.** The user's own files go into an image with `tools/mksd.py` only, which needs Python and
makes the whole image again. 7-Zip reads an image and cannot write one. `sd-tools` is a PC program with a window, in a zip of its
own. It makes an image from what the user picks, or adds files to one. `docs/SDTOOLS.md` is the plan. "Resume here" says how far
it is.
The zip for the Pi gets no `X16.IMG`.

**To do: a drop folder for the X16's cards.** With a folder `6502DOS` for `6502DOS.IMG` on the Pi's card, the Pi copies the files into the
image when it starts. `docs/DROP.md` is the plan. All five steps are built.

**To do, not decided: another system on the same Pi card.** The boot menu could start another system that runs on the Pi without
Linux. The candidates, all GPL-3.0 with a release for the Pi 4: BMC64 (`randyrossi/bmc64`, C64, C128, VIC-20, PET and Plus/4;
Commodore's ROMs are not in it), BMA800XL (`aminch/bma800xl`, Atari 800XL; needs no ROM files), nes-pi (`alessioscand/nes-pi`)
and ZXMetalCircle (`shaeon/ZXMetalCircle`; some of its ROMs are for non-commercial use only). None of them has been run.

- The way to try first is the firmware's `tryboot`: for one start, the Pi reads `tryboot.txt` in place of `config.txt`. The next start
  comes back to our menu. A kernel asks for it with the firmware call `0x00038064`, value 1, before the restart that `RestartPi`
  does. Linux does it that way. It is not tried in Circle, and not known for the Pi 3B.
- BMC64 writes its own `config.txt` when the user picks another machine, which would replace ours. BMA800XL names its Pi 4 kernel
  `kernel8-rpi4.img`, as we do.

**To do: the X16's card in a USB card reader.** `card=USB` in `x16bm.txt` gives the X16 a real SD card in a reader on the
Pi, in place of an image file. The X16's ROM has the FAT32 code, so `core/sdcard.c` needs only 512-byte sectors, by
number: `x16seek`, `x16read`, `x16write` and `x16size`. Circle's `CUSBBulkOnlyMassStorageDevice` has `Seek`, `Read`, `Write`
and `GetSize`. The same card then works in a PC and in a real X16. The open points are the speed over USB, a reader with
no card in it, a card pulled out while the X16 runs, and core 0, which waits for each read. The image file stays the normal way.
The X16 does not get the Pi's own boot card: the Pi writes to that card's FAT32 too, and the two would damage it.

`docs/VERANDA.md` lists what 6502DOS lacks to run Veranda, by added ROM calls or by a port of Veranda. Nothing of it is
built. Veranda runs from the boot menu, under the stock ROM.

**To do, for the Pi 3B.** Build the X16 core for the Pi with `-flto`, as the PC build does. `emulator_loop` calls about ten
small functions in other files after each instruction. Circle's `Rules.mk` links with `$(LD)` directly. How much time it
saves is not measured.

On the Pi 4 with `speed=10` and the kernel of commit `0676df6`, the X16 slows down to about 89% while Veranda starts, and the
sound stutters. The changes below bring it to 100%, with a small stutter left. With `speed=8`, from `build/card-speed8/x16bm.txt`, the start is fine. A start with `speed=10` on the `TIMING=1` kernel
shows which part of the frame takes the time, and `gaps` counts the breaks in the sound. On that kernel, the quiet desktop
after the start shows 100%, `cpu` 11.4, `stall` 0.0, `snd` 0.3, `rest` 4.9, `gaps` 32, `vera` 7.8, `draw` 0.9 and 64C.
During the start it shows 90%, `cpu` 18.4, `stall` 0.0, `snd` 0.4, `rest` 0.1, `gaps` 32, `vera` 4.7, `draw` 1.0 and 63C.
So the time goes into `cpu`, which holds the X16's card. A frame has 16.7 ms.

The reads from the Pi's card are a small part of it. Without a read-ahead, each sector that the X16 reads is a read of its
own, and core 0 waits for it. `loadBlock` in `core/sdcard.c` seeks before each sector. newlib's `fseek` drops its buffer for a file opened with
`r+b`, and that buffer is 512 bytes.

The read-ahead runs on the Pi 4. During Veranda's start it shows 92%, `cpu` 17.8, `stall` 0.0, `snd` 0.4, `rest` 0.1,
`gaps` 30, `vera` 4.9, `draw` 1.1 and 60C, so it does not cure the slowdown. After two reads that go on from the one before, `host_file_read` in
`host/circle/files.cpp` reads up to 32 KB from the Pi's card and serves the next reads from memory. `host_file_write` still
puts whole sectors on the card at once, and copies them into that memory. The images are 1,440,224 (Pi 4), 1,442,896
(Pi 4, `TIMING=1`), 1,410,352 (Pi 3B) and 949,872 (QEMU) bytes.

`audio_step` in `core/audio.c` runs after each X16 instruction. Upstream it divides three times. Two of the results change
only with `MHZ`, and `audio_init` now works them out. A multiplication and a comparison take the third's place, except when
the sound buffer is full. The positions come out the same. It is on the 32 GB SD card, in the `TIMING=1` kernel. During
Veranda's start it shows 94% and `cpu` 17.4, so the slowdown is smaller and still there. The Pi 4 and QEMU images keep
their sizes; the Pi 3B one is 1,412,400 bytes.

With two more changes, the `TIMING=1` kernel shows 99% and `cpu` 16.2 during Veranda's start. The sound still stutters a
little:

- `emulator_loop` in `core/main.c` calls `i2c_step` once after each instruction. Upstream calls it once for each clock. Only the
  first call can find a changed port.
- `video_step` in `core/video.c` multiplies by `pixels_per_clock`, which `video_init` works out from `MHZ`. Upstream
  divides by `mhz` in each call.

On the PC, the test host with no window gives the same result before and after the three changes in `core/`: each frame, the
CPU's state, the X16's memory, the sound samples, the NVRAM and the card image. The normal and the `DRAW=1` build
both pass. The 25 runs have 33,500 frames in all: Veranda's start and a folder opened with the mouse, 6502DOS with `DIR`,
ten programs from `samples/` and the test host, and speeds of 1, 3, 7, 8, 9 and 10 MHz. The test host gives the X16's random
start memory a fixed seed and its clock a fixed time. A build with a wrong sound clock and half of the `i2c_step` calls fails the
runs it was given. `pixels_per_clock` gives the same positions as the division in 100 million steps at each speed from 1 to 10 MHz.
The PC does not show the Pi's speed.

`vera_spi_step` in `core/vera_spi.c` counts whole CPU clocks while a byte is on its way to or from the X16's card. Upstream
adds up SPI clocks and divides by `mhz` after each instruction. A byte ends at the same instruction at each speed from 1 to
10 MHz. At 15, 30 and 35 MHz, upstream's rounding ends some bytes at another instruction. With whole clocks, the
`TIMING=1` kernel shows 100% and `cpu` 16.2 during Veranda's start, and the sound still stutters a little. The
image sizes stay the same.

The status line's times are averages over 5 s, so it does not show a single slow frame. The sound queue plays from
half full. The core's default of 8 buffers of 256 samples is 42 ms, so a delay of more than about 21 ms can empty it.
`host/circle/kernel.cpp` passes `-abufs 16`, which doubles both times. The sound then comes about 21 ms later than with 8.
The change is on the 32 GB SD card, in the `TIMING=1` kernel. Veranda's start shows 100% and `cpu` 16.1, and the desktop
after it `cpu` 10.0. The sound still stutters a little, and `gaps` is 8 after the start. The images are 1,440,240 (Pi 4), 1,442,912
(Pi 4, `TIMING=1`), 1,412,416 (Pi 3B) and 949,888 (QEMU) bytes.

The same test on the PC passes with the `vera_spi_step` change too, in 31 runs: the 25 above, Veranda at 6 and 9 MHz and 6502DOS at 3, 6, 7 and
9 MHz. The four runs with a faulty build fail when a byte takes twice as long, and pass when it ends one clock early or late.
So the runs do not show an error of one clock. Three million bytes with random instruction lengths, at each speed from 1 to
10 MHz, all end at the same instruction with both counters.

The 32 GB SD card has the Pi 4 kernel without `TIMING=1` and `build/card-speed8/x16bm.txt`, which differs
from `build/card-x16/x16bm.txt` only in `speed=8`. With both, Veranda's start is fine on the Pi 4.

PLAN section 5 lists the open questions. None blocks phase 0. The target is the Pi 3B. The Pi 4 kernel still
builds. Both ROMs are in scope.
The user has no serial adapter.

## Resume here

X16BareMetal is parked since 2026-12-30, by the user's decision. `README.md` says so and points to X16MetalCircle,
`github.com/shaeon/X16MetalCircle`. Beta 3 is the fallback.

- The clone is `C:\dev\X16MetalCircle`. Its `local/HANDOFF.md` holds the state of the work there. It is not in git.
- The 8 GB card has X16MetalCircle 1.0.3 with 6502DOS since 2026-12-30. What was on it before is in `build/card-backup-2026-12-30-8gb`.

0.1.0 Beta 3 is released on 2026-12-30, at the tag `v0.1.0-beta3`. The zips are made from commit `df35ac5`. It passes on the
Pi 4, by the user's test of the same day: `NETSTAT` and `NETTIME`, `X16BM\PADTEST`, and `GAMEPAD.PRG` with the stock ROM.

- `via_step` in `core/via.c` has a fix in one line, marked `X16BM`. When a step ends at the clock after timer 1 passes 0, the clocks down
  to 0 counted twice, so a timer 1 that runs freely was a few clocks ahead from then on. x16-emulator has this fault at `15ebcbb`. The fix is
  the one in `shaeon/X16MetalCircle`. It is not in Beta 3. The Pi 4 kernel, 1,485,152 bytes, and `build/x16bm.exe` have it, and compile. It is not run.
  The other kernels do not have it. `README.md` credits that project.
- `shaeon/X16MetalCircle` on GitHub is another port of x16-emulator `15ebcbb` over Circle, GPL-3.0, for the Pi 3, 4 and 5. Its `docs/PORTING.md`
  says how it works.
- The four files of `build/card-beta3-test` are on the 32 GB card since 2026-12-30. The image took 71.5 s over Wi-Fi.
- `docs/MANUAL.md` is the book for a new user, from an empty SD card on. It is not in the zips. Its file, clock, color
  and BASIC examples ran in x16emu R49. `TED`, `XT` and the steps on the Pi are from the help and the source. The three files that it
  links for the Wi-Fi are the ones of `build/wlan`, byte for byte.
- The second book, the 6502DOS User's Guide, is `docs/GUIDE.md` in `C:\dev\6502DOS`, with `docs/REFERENCE.md`. `README.md` and
  `docs/MANUAL.md` link to it on GitHub.
- Both zips are in `build/release`: `X16BareMetal-0.1.0-beta3-pi4.zip` and `sd-tools-0.1.0-beta3.zip`, 12,545,687 bytes. New since
  Beta 2: 6502DOS 0.1.7 Beta 7, the clock from a time server, and the test programs of sd-tools for 6502DOS.
- The kernel is the one of `build/card-dos-2026-12-29-nettime`, byte for byte, which passes on the Pi 4.
- In sd-tools, "Test programs" and `-tests` work for 6502DOS too. A card of 6502DOS gets `PADTEST.COM` in `\X16BM`. The network test is
  `NETSTAT`, a part of 6502DOS. `sd-tools/mkfiles.py` compiles `samples/*.UXB` with the compiler in `C:\dev\6502DOS`.
- All 22 tests of `sd-tools/tests.py` pass with the exe of the zip. `6502DOS.IMG` of 0.1.0 Beta 2 takes the new files of 6502DOS with
  `-from` and `-6502dos`, and keeps the user's files. The zip for the Pi starts in x16emu R49, and `CHKDSK` finds no error.
- `build/sdtools-beta3` has the sd-tools zip, unpacked, with the downloads in place.
- `build/card-beta3-test` is for the Pi: the kernel and the ROM of the zip, `BETA3.IMG` made by the exe with `-6502dos -tests`, and the
  user's settings with `card=BETA3.IMG` and `card.X16.ROM=SDTX16.IMG`, which is there since the Beta 2 test and has `/X16BM`. The settings from before are `build/card-dos-2026-12-29-nettime/x16bm.txt`.
- Not run on a Pi: the wait for R with one ROM.

`main` has the network and the X16's network card. The branch `network`, in the folder `C:\dev\X16BareMetal-network`, has the same
code. The `build` folder there has the files of the network's tests: `NET.IMG`, `nettest`, `nettest3` and `card-net-2026-12-26`.
The code passes `tools/qemunet.py test` and the Gopher browser in QEMU. The images are 1,482,288 (Pi 4), 1,485,280 (Pi 4, `TIMING=1`),
1,454,416 (Pi 3B) and 997,552 (QEMU) bytes, and 1,000,528 bytes for the kernel of `tools/qemunet.py`. The largest `_end` is
`0x42A0F8`. The Pi images in the two folders differ only in the build time that they show.

- On the Pi 4 over Wi-Fi, the kernel without `TIMING=1` passes with `network=on`. 6502DOS starts, `DIR` lists the files of
  `6502DOS.IMG`, and the title line says `Commander X16 - 6502DOS`. The stock ROM starts with `X16.IMG`. Veranda's Term reaches
  `telehack.com`.
- The 32 GB card has that kernel and `build/card-net-2026-12-26/x16bm.txt`, the user's own settings with `network=on`. The kernel
  without the network is there as `.bak`, and so are the settings of the sd-tools test. `NET.IMG`, `SDTX16.IMG` and `SDTDOS.IMG`
  are there too, and no setting names them.
- Not tested: the merged kernel on a Pi 3B, and the merged `build/x16bm.exe`.

Step 3 of `docs/NETWORK.md`, the network card on the Pi, is built. It passes its tests in QEMU and on the Pi 4 over Wi-Fi.

- With `network=on` in `x16bm.txt`, the kernel gives the core `-serialcard`, so the X16 has the card at `$9FE0`. Without it there is no card.
- `host/circle/net_socket.cpp` has the functions of `core/net_socket.h` over Circle's `CSocket`, for TCP over IPv4. The card calls them on
  core 0. `NetSocketsPoll` does the work on core 3, called from the loop in `online.cpp`. Two rings of 16 KB in each socket carry the data.
- Each dial is a Circle task of its own. The card waits 10 s for it, as on the PC. At most 8 dials run at a time: Circle stops the Pi at more
  than 20 tasks, and a dial without an answer goes on for about 190 s. Without an address, a dial fails at once, with `NO ANSWER`.
- Bytes from the X16 wait up to 5 ms for more, because each call of `CSocket::Send` makes a packet of its own.
- `tools/qemunet.py test` runs with the card and passes in 57.3 s: 360,000 bytes at `-rate 12`, 28,442,624 bytes without `-rate`, and
  1,043 short connections with 500,000 bytes after them.
- The Gopher browser on `build/NET.IMG` passes in QEMU, under the stock ROM. The menu of `gopher.floodgap.com`, a text document and B
  for back work, each over its own connection, and both sides close each one. The X16 runs at 8% to 14% there, so the run takes 86 s
  and says nothing about the speed on a Pi.
- On the Pi 4 over Wi-Fi, with the `TIMING=1` kernel at 8 MHz, the browser shows the menu of `gopher.floodgap.com`. The speed stays at
  100%, with `cpu` 11.3, `stall` 0.0, `snd` 0.4, `rest` 5.0, `gaps` 0 and 68C.
- QEMU's screen pictures show the browser's text in cyan. On the PC and on the Pi 4 it is yellow.
- Veranda's Term works there too: `ATI` shows the modem's name, and Connect reaches `telehack.com`. The readings are 100%, `cpu` 12.8,
  `stall` 0.0, `snd` 0.4, `rest` 3.5 and `gaps` 1. `gaps` stays at 1 while text comes in. Where that one gap comes from is not known.
- Veranda's Gopher, Chat and FTP work there too, and `gaps` is still 1 after them.
- Not tested: a dial that the server refuses or does not answer, the time and the readings of a download on the Pi, a Pi 3B, and the
  Pi's Ethernet port.
- `tools/mkrelease.py` puts the fork's notice in the release zip, `licenses/netcard.txt`, from `release/netcard.txt`.
  `build/release/X16BareMetal-0.1.0-beta2-pi4.zip`, 2,627,225 bytes and 25 files, has it.

Step 2 of `docs/NETWORK.md`, the network card on the PC, is built. The Gopher browser of x16net passes with it, and so do Veranda's
Term, Gopher, Chat and FTP.

- `-serialcard` puts a TexElec Serial & ESP32 card at `$9FE0` in `build/x16bm.exe`. `-serialcard 9F60` puts it at another address.
- `core/netcard.c`, `core/netcard.h` and `core/net_socket.h` are from commit `11da01f` of the fork `github.com/oodler577/x16-emulator`,
  branch `serial-network`. `netcard.c` has one marked change, which accepts `AT&M` and `AT&D`. The other two have none.
- `host/sdl/net_socket.c` opens TCP connections over IPv4, with a thread for each socket. TLS, SSH, UDP, `AT&G` downloads, `ATA`
  and the card's RS-232 port are left out. The card answers `ERROR` to those commands.
- `netcard.c` adds 32,592 (Pi 4, `TIMING=1`) and 30,544 (Pi 3B) bytes to the kernels.
- `build/NET.IMG` is a card of 64 MB with the Gopher browser of x16net as `AUTOBOOT.X16` and `GOPHER.PRG`, and with `X16NET.BIN`:
  `tools/mksd.py build/net-card build/NET.IMG --clusters 127006`. `build/VERANDA.IMG` is a copy of the main folder's.
- The test, in the branch's folder: `BM.BAT -rom C:\8bitProgramming\x16emu\rom.bin -sdcard build\NET.IMG -serialcard`. The browser starts by itself.
  Enter twice opens `gopher.floodgap.com`. When BASIC shows, `LOAD"GOPHER.PRG"`, then `RUN`. The menu, a text document and B for back
  work, each over its own connection. With `-log s`, the mean load is 43% of a frame, and no frame is late once the browser connects.
- The test with Veranda: `BM.BAT -rom C:\8bitProgramming\x16emu\rom.bin -sdcard build\VERANDA.IMG -serialcard -capture`. In BASIC, `DOS"CD:VERANDA"`, then
  `BOOT`. Term is in `/VERANDA/APPS/Internet`: `ATI` shows the modem's name, then Connect. Then Veranda Gopher, Veranda Chat and Veranda FTP.
  Term reaches `telehack.com:23` from its own list. Chat logs in to Libera.Chat. FTP lists `ftp.gnu.org` and downloads 261,762 bytes
  in 55 s, 4.6 KB/s, and the file on the card has the server's bytes. With `-log s`, the mean load is 54% of a frame. 1% of the frames
  of the download are late, and 1.5% of the whole run.
- The search box of Veranda Gopher shows no label. That is a fault of Veranda 1.1.1: `texts` in `apps/gopher/main.c` puts the label in `r5`,
  and `askbox` shows `r6`. The query reaches the server.
- Not tested: an upload with Veranda FTP, and Term's XMODEM.

Step 1 of `docs/NETWORK.md` is built. It passes `tools/qemunet.py` in QEMU, and its test on the Pi 4 over Wi-Fi.
`network=on` in `x16bm.txt` starts the Wi-Fi, or the Ethernet port, before the X16. Circle's scheduler and
the network's tasks run on core 3, which was free. The Pi joins the network while the X16 runs.

- `host/circle/online.cpp` has the network on core 3. `NetworkOpen` in `host/circle/receive.cpp` starts it, for R too. Without
  `network=on`, core 3 sleeps.
- The linker's `--wrap` sends each call of `CScheduler::Yield` from outside Circle's `scheduler.cpp` through `online.cpp`. A call from
  another core than the scheduler's does nothing. The disassembly of the `TIMING=1` kernel shows it for `_close`, which `fclose`
  calls on core 0.
- The firmware calls of the network are in its start: the clock of the Wi-Fi's SD interface and the Ethernet port's address. Core 0 waits in
  `NetworkStart` for its end.
- With `TIMING=1` and `network=on`, the status line shows the network in place of `vera` and `draw`: `net joining`, the Pi's
  address, or the speed of the data that arrives, such as `net 850K/s`. `net failed` means that it did not start.
- `tools/netload.py ADDRESS` sends data to TCP port 6503 of that kernel for 60 s, which drops it. `-rate 12` sends as much as the
  X16's network card can take. Other kernels do not listen.
- A build in the branch's folder takes the libraries of the main folder:
  `make -j4 STDLIB=/c/dev/X16BareMetal/upstream/circle-stdlib`, with `TIMING=1` as before. `PI3=1` takes `circle-stdlib-pi3` there, and
  `QEMU=1` takes `circle-stdlib-qemu`.
- The images are 1,446,816 (Pi 4), 1,449,904 (Pi 4, `TIMING=1`), 1,418,992 (Pi 3B) and 961,104 (QEMU, `TIMING=1`) bytes. The largest `_end` is `0x40EA38`.
- In QEMU 11.0.91, the `TIMING=1` kernel started 13 times, 7 of them with `network=on`, for 65 s to 180 s each. Each start reached the
  running X16, with and without `-device usb-net`. One start with `network=on` stood still for 33 s, which is the first QEMU trap
  above. In QEMU 11.2.0 it started 57 times, 55 of them with `network=on`, for 12 s to 55 s each, without a crash or a freeze.
  The status line came in 50 of them, with 2.6 ms as the longest `stall`. The other 7 ended at 12 s, before their first one.
- `tools/qemunet.py` tests a connection in QEMU, with a kernel that has the two changes to Circle's USB code. In the branch's folder,
  `build` takes `-upstream C:\dev\X16BareMetal\upstream`. The Pi gets the address 10.0.2.15, 11 s after QEMU starts. It takes 360,000
  bytes in 30 s at `-rate 12`, and 28,442,624 bytes in 32 s without `-rate`. 11,111 short connections, a quarter of them cut off, gave no
  crash and no freeze. The Pi refused 4,723 of them, because others waited. After them it takes each byte of `tools/netload.py`.
- In QEMU the first DHCP answer does not arrive, so the address comes 4 s later. It is the same with R, where the network runs on core 0.
  Whether a Pi loses it too is not known.
- The test on the Pi 4 over Wi-Fi, on 2026-12-26, with the `TIMING=1` kernel at 8 MHz and `MUSIC`. The user reports clean sound in
  both runs of `tools/netload.py`:

  | Run | Data | Status line |
  |---|---|---|
  | Network off, without `MUSIC` | None | 100%, `cpu` 10.7, `gaps` 0 |
  | `-rate 12`, 60 s | 720,000 bytes, 12.0 KB/s | `gaps` 0 |
  | Without `-rate`, 60 s | 36,503,552 bytes, 606.8 KB/s, up to 1,109 KB/s | 100%, `cpu` 10.7, `stall` 0.0, `snd` 1.0, `rest` 4.9, `gaps` 0, 523 KB/s, 68C |

  `gaps` is still 0 after the last run.
- Not tested: the Pi's own Ethernet port, a Pi 3B, and `MUSIC` on this kernel with the network off.
- Not known: how much heat core 3 adds, since its tasks ask the Wi-Fi chip all the time. The temperature with the network off is not noted.
- `build/nettest/x16bm.txt` holds the settings of the test: `network=on` and `card.X16.ROM=TEST.IMG`. On the 32 GB card, `MUSIC.PRG` is in
  `/X16` of `TEST.IMG`. The `X16.IMG` there has no `/X16BM`.

The X16's card is `6502DOS.IMG`, not `SD.IMG`: in the kernel, `x16bm.txt`, the tools, sd-tools, the `.BAT` files, `payload/` and
the texts. The release of `C:\dev\6502DOS` has the new name too. Its folder for the user's files is `6502DOS`, not `SD`. A card
with only an `SD.IMG` starts without an X16 card, unless `card=SD.IMG` is in its `x16bm.txt`.

The status line above the frame says "Commander X16 - 6502DOS" when the ROM file's name starts with `6502DOS`, and "Commander X16"
for another ROM. `CKernel::Run` gives the name to `TitleRom` in `host/circle/log.cpp`. The `TIMING=1` kernel does not add it.

- In QEMU, a card with an old `SD.IMG` beside the new image and `card=6502DOS.IMG` starts 6502DOS on `6502DOS.IMG`. With
  `-append "width=800 height=600"` the line shows, right for both ROMs.
- `EDIT.COM` and `FONTEDIT.COM` run in x16emu R49 from their folders in `C:\source\xcbasic`.
- `build/card-dos-2026-12-26b` has the ROM and the 64 MB card of the TED change. The two go together. They start in QEMU, and
  the 32 GB card got both over Wi-Fi on 2026-12-26, in 53.6 s.
- `build/card-dos-2026-12-26c` has the 64 MB card with `HELPUXC` and the same ROM. It runs in x16emu R49. The 32 GB
  card got the image over Wi-Fi on 2026-12-26, in 53.8 s. The image from before, of the TED change, is `6502DOS.IMG.bak` there.
  The start, the title line, `HELPUXC`, `TED`, and TED from XT and XBASE pass on the Pi 4, by the user's report.
- `build/card-dos-0.1.5` has 6502DOS 0.1.5 Beta 5: the ROM and a 64 MB card, which is `payload/6502DOS.IMG` with `PADTEST.COM` in
  the root. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 105.5 s. The files from before are there with `.bak`.
  On the Pi 4 `PADTEST` works with the USB joystick of THEC64 Mini, by the user's report. No SNES pad was tried.
- `build/card-dos-2026-12-29` has the ROM and the 64 MB card of 6502DOS commit `da28b94`: `JOY` in MSBASIC, `NETSTAT`, and the
  new end of `startup.cmd`. `PADTEST.COM` is in the root. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 62.4 s.
  `x16bm.txt` was not sent: the one there has `network=on`. On the Pi 4 the start-up text, `NETSTAT` and `JOY` pass, by the user's
  report.
- `build/card-dos-2026-12-29-help` has that card with the BASIC help of 6502DOS commit `8186c73`, and the same ROM. No other file
  differs. The 32 GB card got the image over Wi-Fi on 2026-12-29, in 114.9 s. `HELPBAS` passes on the Pi 4, by the user's
  report.
- `build/card-dos-2026-12-29-switch` has that card with the help switch of `SHUTDOWN` and `RESTART`, 6502DOS commit `01ceec0`, and
  the same ROM. The 32 GB card got the image over Wi-Fi on 2026-12-29, in 130.3 s.
- `build/card-dos-2026-12-29-kernel` has the ROM and the card of 6502DOS commit `996e9f8`: `CHKDSK` prints `Busy...`, and
  `CHKDSK TO FILE` works on a card with a problem. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 92.0 s.
- `build/card-dos-2026-12-29-redirect` has the ROM and the card of 6502DOS commit `3089c3f`: the shell takes `>`, `>>` and `<`, and
  the kernel finds the clusters of a deleted file again. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 56.1 s. The
  redirects, `HELP TO`, `CHKDSK` and `SHUTDOWN -?` pass on the Pi 4, by the user's report.
- `build/card-dos-2026-12-29-line` has the ROM and the card of 6502DOS commit `1ea4bbc`: the DOS prompt has a line editor, and the
  long lines of the help are shorter. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 52.3 s. The line editor passes
  on the Pi 4, by the user's report.
- `build/card-dos-0.1.6` has 6502DOS 0.1.6 Beta 6, commit `5319e1e` on GitHub: the ROM and the files of its release zip, on a 64 MB
  card with `PADTEST.COM` in the root. The 32 GB card got both over Wi-Fi on 2026-12-29, the image in 65.6 s. Beta 6 passes on
  the Pi 4, by the user's report.
- `build/card-dos-2026-12-29-nettime` has the card of Beta 6 with `NETTIME`, `NETSTAT` and the help changed, the Pi 4 kernel that
  sets the clock from the network, and an `x16bm.txt` with `network=on`, `timezone=` and `summertime=`. The ROM stays the one of
  Beta 6. The 32 GB card got the three files over Wi-Fi on 2026-12-29, the image in 65.3 s. Its kernel
  and its `x16bm.txt` are the ones there now. The clock, `NETTIME` and `NETSTAT` pass on the Pi 4, by
  the user's report.
- `build/card-dos-2026-12-29-mouse` has 6502DOS commit `7d7ac60`: the card of the entry above with `-?` for the shell's statements, the cursor of overwrite mode,
  `MOUSE` in MSBASIC and the sample `mmenu.prg`, and its ROM. The two go together. The 32 GB card got both
  over Wi-Fi on 2026-12-29, the image in 57.1 s, and they are the ones there now. The files from before are there with `.bak`.
  `-?`, the cursor, `MOUSE` and `mmenu.prg` pass on the Pi 4, by the user's report.
- `build/card-dos-0.1.7` has 6502DOS 0.1.7 Beta 7: the ROM and the files of its release zip, on the card of the entry above. The ROM
  differs in the version only. It is not on the 32 GB card yet.
- The Pi 4 ran 6502DOS 0.1.4 Beta 4: `VERSION`, `XBASE`, `SHUTDOWN` and `RESTART` pass, by the user's report.
- The 32 GB card got `6502DOS.IMG` of 64 MB in 62.5 s, `x16bm.txt` and the Pi 4 kernel over Wi-Fi on 2026-12-26. They are in
  `build/card-dos-2026-12-26` and `build/circle`. Its `x16bm.txt` is `build/card-speed8/x16bm.txt` with the new name. `SD.IMG` on it is
  the one of 0.1.4 Beta 4, and `SD.IMG.bak` is the user's from before. No setting names them.
- The images are 1,446,320 (Pi 4), 1,448,912 (Pi 4, `TIMING=1`), 1,416,512 (Pi 3B) and 955,520 (QEMU) bytes. The builds with `NOYM=1`
  and `DRAW=0` are not made again. The Pi 4 and QEMU builds took 18.4 s and 8.4 s, one after the other, and the `TIMING=1`, Pi 3B
  and PC builds 11.1 s, 12.4 s and 20.1 s side by side.

The drop folder of `docs/DROP.md` has its steps 1 to 5. `DropFolders`, in `host/circle/drop.cpp`, moves the files of a folder such as
`X16` on the Pi's card into `X16.IMG`, for each folder with an image of its name. `CKernel::Run` calls it between `ClockLoad` and
`BootMenu`. `ClockLoad` runs once now, right after `SettingsLoad`, so that the files get their dates from the X16's clock. The files
that arrive over the network do too.

- In QEMU, 17 cards pass: two images in one start, 300 files with long names, a full image, names that are taken, a 4 MB image, a cut-off
  one, a file that is not an image, wrong counts of free clusters, names in other scripts, an image in 10,033 pieces on the card,
  the dates, `build/X16.IMG` with 101 files, and four starts that end in the middle of the copy. After each one the test compares
  every file, the two file tables and the count of free clusters. A start with nothing to copy changes no image.
- 7-Zip, 6502DOS with `CHKDSK`, and the X16's ROM read the images that the Pi's kernel has filled.
- `build/drop-test/` holds the tests: `drop2_test.py`, then `drop2_emu.py` for 7-Zip and `drop2_emu2.py` for the two ROMs.
- It works on the Pi 4, by the user's report. The images are 1,446,224 (Pi 4), 1,448,896 (Pi 4, `TIMING=1`), 1,416,352 (Pi 3B)
  and 955,424 (QEMU) bytes. The largest `_end` is `0x40E008`.
- The 8 GB card has the kernel of commit `71b79e3`. The user's test moved the folder `DROPTEST` into its `X16.IMG`: 101 files,
  1,350,560 bytes, with `BIG.BIN` of 1 MB, 99 small ones and `HELLO.PRG`, which prints "THE DROP FOLDER WORKS!". The same files
  are in `build/drop-test/X16`. The card's former kernel, settings and `X16.IMG` are in
  `build/card-backup/8gb-card-2026-12-24-b`.
- On the Pi 4 those 101 files take 10 to 20 s, by the user's guess, with a slow card of 8 GB. The user finds that good enough.
- `tools/mkrelease.py` puts a `6502DOS.IMG` of 64 MB in the zip. It makes it from `payload/6502DOS.IMG` with `sd-tools/image.py` and
  compares every file, date and mark. The zip has 2,544,597 bytes then. `tools/mkcard.py` still copies `payload/6502DOS.IMG`, of 4 MB,
  to a card that has none.
- `build/drop-test/drop4_test.py ZIP` tests the zip's image, in 18 s: 7-Zip finds the same files as in the old one, 6502DOS writes on
  both in x16emu with `CHKDSK` 0, and the QEMU kernel moves a folder `SD` into it. 6502DOS starts on it in QEMU. The two tests in
  `build/drop-test` still use the name `SD.IMG`.
- 6502DOS works on that image on the Pi 4, by the user's report. `CHKDSK` stands still for about 6 s on it before it prints its
  result. That is item F36 in `C:\dev\6502DOS\docs\TODO.md`.
- The 32 GB card has the kernel of commit `71b79e3`, `build/card-speed8/x16bm.txt`, and that image as `DOS64.IMG`, which no setting
  names. The 64 MB took 66.9 s over Wi-Fi, saved and checked. "Resume here" says what it has since 2026-12-26.
- Step 5: `release/INSTALL.TXT` and `README.md` tell how to use the folder and how to make an old `6502DOS.IMG` bigger. Both ways to do that
  give 64 MB with every file the same, on the PC. `INSTALL.TXT` names sd-tools on the releases page, so the two go up together.

`sd-tools` has all seven steps of `docs/SDTOOLS.md`: the image part, the downloads, the switches, the window, `SDTOOLS.EXE`
with its zip, and the texts. All 22 tests of `sd-tools/tests.py` pass with the exe from the
unpacked zip below. No test there covers a Stop while GitHub does not answer. By a check of its own, with a server on the PC in
GitHub's place, the window stops after 0.08 s when the server never answers, and after 0.13 s when a download stands still.

- Commit `ab18c4b` has four changes, and the user has not tried them yet. The list shows "Starting..." after a click on "Make the
  image". Veranda, XFMGR2 and GPC say "A download of" before their size, as the standard card does. Stop does not wait for GitHub:
  `Site.pieces` in `sd-tools/sources.py` reads the network in a thread of its own. When GitHub answers with an error and an
  earlier download is used, the list says "GitHub answers 504" with the error's number.
- The zip is `build/release/sd-tools-0.1.0-beta2.zip`, 12,542,369 bytes. `sd-tools/mkzip.py` makes it. It is in the release of
  0.1.0 Beta 2 on GitHub.
- `build/sdtools-beta2/SDTOOLS.EXE` is that zip, unpacked, with the downloads in place except Veranda's. `build/sdtools-try` is an older
  one, which still uses the name `SD.IMG`.
- The pictures of XFMGR2 and Veranda in `build/sdpics/` are looked at: XFMGR2 shows its two panes, and Veranda its desktop.
- **Trap.** PyInstaller can miss a change to a `.py` file that is saved while it runs. The next build then takes 3 s and the exe has
  the old code. Delete `build/sd-tools/work` and build again.
- In the window, the user made an image with Veranda: 156 files, 64 MB, all read back the same. GitHub did not answer, and the
  earlier download was used.
- To do, step 6: the user reads `sd-tools/SDTOOLS.TXT` and `release/INSTALL.TXT`.
- Step 7 passes on the Pi 4, by the user's report. `build/card-beta2-test` has the two images, of 64 MB each, made by the exe.
  `SDTDOS.IMG` starts 6502DOS, with `DIR` and `CHKDSK`. `SDTX16.IMG` has Veranda, XFMGR2, GPC and the test programs. Veranda shows
  its desktop, the mouse works, and XFMGR2 shows its two panes. Each image took 138 s over Wi-Fi.
- `SDTOOLS.TXT` has a part "On a Mac or Linux". The zip holds the five `.py` files, which are the program's whole source. On Ubuntu
  26.04 with Python 3.14, from the unpacked zip, the switches make an image for each ROM, and both work in x16emu. The window opens
  there with python3-tk 8.6. Nothing is tested on a Mac. The image picker shows `*.img` and `*.IMG`, because Linux keeps them apart.
- `tests.py -exe` and the downloads use GitHub's API, which allows 60 calls an hour without an account. After that it answers 403.

GPC, in `C:\dev\CmdrX16\dos_tools\x16-blitz-compiler`: a compiled program that ended without `END` crashed, because
`SaveCodeAndExit` in `source/compiler/source/main/compiler.asm` ended each program with `PCD_EXIT`, whose handler is `jmp $FFFF`.
The fix writes `END` there. The user approved the assembly. It is committed there as `e575e89`, with `buildnum.txt` at 1.2.1, and
not pushed.

- `make libs` builds it in 8 s. Only `GPC.BIN` changes, from 33,366 to 33,371 bytes. The runtime stays build 133.
- 17 programs, self-contained and shared: with 1.2.0, 13 crash. With the fix, all 17 give BASIC back and run a second time. Four of them
  have `GP.BANKED` regions. A compile started from the front end works, with its first keyboard drain left out so that queued keys
  arrive.
- The six suites in `compiler-runtime`, `dctest.py` and `bstrtest.py` pass. `shared_test.py` stops at its step WARM, which is
  out of date. `dcstrip.py`, `fntest.py` and `banktest3.py` lack test programs that are not in Git.
- `build/gpc-fix/` holds the tests and the fixed engine as `GPC-fixed.BIN`. The scripts expect copies of the GPC folder beside them.
- The review is in `build/gpc-fix/review/REPORT.md`. It does not cover the `GP.*` words, banked programs or the front end.

Six more bugs of GPC are fixed in the same folder, on the user's word. They are committed there as `8fc5c66`, not pushed. The runtime is
build 134.

| Bug | File under `source/` |
|---|---|
| `FOR ... STEP n` ran too long when the index passed a multiple of 256 without landing on it | `runtime/source/commands/next.asm` |
| `-X^2` gave `(-X)^2` | `compiler/source/evaluate/term/term.asm`, `expression.asm` |
| The rest of a line after `DEF FN` was dropped | `compiler/source/commands/deffn.asm` |
| The rest of a line after `DATA` was dropped | `compiler/source/commands/data.asm` |
| `VAL`, `READ` and `INPUT` misread `+3` and `1E-2` | `runtime/source/functions/strings/val.asm`, `ifloat32/source/utility/float/tofloat.asm` |
| `INPUT#` past the end of a file hung | `runtime/source/commands/input.asm` |

- `make libs` takes 9 s, `make -C source/runtime gpc-rt` 1 s, `make -C source/gpc build` 10 s. `GPC.BIN` is 33,467 bytes.
- `make libs` packs three `tokenise.zip` files again. Put them back with `git checkout` before a commit.
- 27 programs give what ROM BASIC gives, apart from the last digit of a power and the known differences below. The file programs give
  the same on a PC folder and on a card image.
- The 12 samples compile to the same bytes as before. The six suites, `dctest.py`, banked regions, `GP.IF` blocks, `INPUT` from the
  keyboard and a compile from the front end pass.
- A program compiled shared names its runtime by number. The front end `source/drive/GPC.PRG` is rebuilt for 134. `GPC.HELP`,
  `GPC.ERR` and `GPC.GUI` are rebuilt for the release.
- The samples need the BASLOAD-GPC of `source/drive/`, 10,088 bytes. Most sample folders hold one of 9,478 bytes, whose symbol file
  the compiler refuses with `UNKNOWN VARIABLE IN {}`.
- `build/gpc-fix/` holds the three fix scripts, and the tests in `check2/` and `reg/`.
- Known problems that stay: a long loop on one line that builds a string hangs; `FN` before its `DEF` does not compile; `=` between
  large numbers is approximate; `A%=-1.9` gives -1; past the end of a file `INPUT#` gives an empty item, where ROM BASIC keeps the old
  value.
- The release is built and committed there, not pushed: `release/gpc-release-1.2.1.zip` in the GPC folder, 359 files, 1,605,307 bytes, SHA-256
  `f919b4ff014161c9819d551e36de8ecfc35606c23f0560fd9e9513b47aa4ff30`. The samples build in 106 s side by side with
  `build/gpc-fix/release/build.sh`.
- Against the 1.2.0 zip only `GPC.BIN`, the runtimes, the compiled programs, `README.md` and `RELEASE-NOTES.md` differ, and the build
  numbers in GPBMODS and GUI-LITE.
- From the zip, 12 programs start with the same screen as in 1.2.0, and the 27 test programs give the tested results.
- `USER-RUNS/tmp-emu.bat` in the GPC folder starts x16emu on the staged release, for the user's own test.
- To do for 1.2.1: the user's test, the push of the GPC commits, and the release on GitHub with the tag `V1.2.1`. After it,
  `docs/SDTOOLS.md` still names GPC 1.2.0 in two places.

The wait for R on a card with one ROM is built, in `host/circle/bootmenu.cpp`. In QEMU, on a card with the files of the
Beta 1 zip, the ROM is read 3.2 s after the mount without a key and right after Enter or 1. R shows the receive screen,
and Escape there restarts. With two ROMs the menu's keys and its 10 seconds are as before. With no ROM the log says
"Cannot open 6502DOS.ROM". It is not yet run on a Pi. The images are 1,440,288 (Pi 4), 1,442,960 (Pi 4, `TIMING=1`),
1,412,464 (Pi 3B) and 950,000 (QEMU) bytes. The largest `_end` is `0x40C188`.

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
screen.

PLAN phase 4, step 3 is built, untested. At the first frame `host_frame` makes its own
`CBcmFrameBuffer` at the display's size with two buffers, one above the other, and fills both with
black by DMA. The screen device still points at the old frame buffer and must not draw again. Each
frame, in C2DGraphics's order, it waits for the vertical sync, copies the picture into the hidden
buffer and shows that buffer with `SetVirtualOffset`. The wait blocks the core for up to one display
frame. The kernel runs the core without `-warp`: in `-warp` the core draws 1 frame in 64. The core
logs its title every 5 s; the title holds the speed only under 100%. The kernel images are 826,224
(Pi 4), 747,344 (QEMU) and 764,944 (Pi 3B) bytes. The test: in QEMU, `build/circle-qemu/kernel8.img`
must show the log, then the 6502DOS screen at 1 times, with the "Display" line on the serial port.
On the Pi 4 at 1920 by 1080, the frame shows at 2 times, 1280 by 960, at 320,60, with no tearing.
A "Cannot set up the frame buffer" line or a black screen sends the test back to step 2b at
`110cbd9`. Should the X16's work and the wait together pass one display frame, the core waits for
every second vertical sync and runs at half speed. QEMU's answer to `PROPTAG_WAIT_FOR_VSYNC` is
unknown.

Step 3 passes in QEMU on `build/QPI.IMG`. The serial port shows "Display 640x480, frame at 1
times, 640x480 at 0,0" and then `x16: Commander X16 (14%)` every 5 s. A screen dump at 20 s shows
the 6502DOS start screen; one at 90 s shows the `C:\>` prompt. QEMU takes a screen dump with no
window: `-display none -monitor tcp:127.0.0.1:4471,server,nowait`, then the monitor command
`screendump <file>.png -f png`.

A status line shows the core's title in the black above the frame. `host_title` sends the title
to the log and to `VideoStatus` in `video.cpp`, which draws it centered with Circle's `Font8x16`,
doubled when the frame is doubled, into both buffers by DMA. With no room above the frame, as at
640 by 480, there is no status line. The title is "Commander X16 (NN%)" under 100% and "Commander
X16" at 100%. Every pixel's fourth byte is 255, as in Circle's `COLOR32`: Circle sets no alpha
mode, and the X16 frame has 0 there. The kernel images are 826,080 (Pi 4), 749,184 (QEMU) and
766,784 (Pi 3B) bytes. In QEMU with `-append "width=800 height=600"`, the serial port shows
"Display 800x600, frame at 1 times, 640x480 at 80,60" and a screen dump at 45 s shows
"Commander X16 (16%)" centered above the `C:\>` prompt.

`build/card3` holds these kernels, with and without the YM2151. `build/card` holds the step 3
kernels of phase 5, below. The Pi 4 test:
the boot log, then the 6502DOS prompt at 2 times, 1280 by 960, with no tearing, and the status
line in the 60 rows above it at 2 times. A status line with no percentage means 100%. Booting
`kernel8-rpi4-noym.img` by `config.txt` gives the same without the YM2151.

Step 4 is in `config.txt` and `config-pi3.txt`; the kernel takes the size the firmware reports.
`hdmi_mode=4` in place of mode 16 gives CEA 1280 by 720: the frame at 1 time at 320,120, with the
status line above it. `hdmi_group=2` with `hdmi_mode=4` gives DMT 640 by 480: the frame fills the
screen, with no status line. The cards hold these files. Neither size has been run.

PLAN phase 5, step 1 is done: the USB keyboard facts are in the state list above. The raw call
runs in interrupt context and the core is not reentrant, so the raw call queues the key changes
and `host_poll` hands them to `handle_keyboard`.

Step 2 is built: `KeyNumber` in `host/circle/keymap.cpp`.

Step 3 is built and not yet run: `host_poll` in `host/circle/input.cpp`, with key repeat. The
kernel images are 828,560 (Pi 4), 791,168 (QEMU) and 808,768 (Pi 3B) bytes. The test, in QEMU, from
the repo's folder:

    qemu-system-aarch64 -M raspi3b -kernel build/circle-qemu/kernel8.img -drive file=build/QPI.IMG,if=sd,format=raw -semihosting -serial stdio -device usb-kbd

At the `C:\>` prompt, `DIR` and Return must list the card. Shift with a letter or digit must give
the shifted character. A held letter must repeat, and stop when it goes up.

`build/card` holds the step 3 Pi 4 kernels, with and without the YM2151, for the same typing test
on the Pi 4. `build/card3` holds the kernels from before steps 2 and 3, with no keyboard. The
`NOYM=1` kernels for the Pi 3B and QEMU are not rebuilt.

`host_poll` takes a keyboard plugged in after boot, which is step 4; that is not tested. Next is the
QEMU test, then step 4. The phase is done when keys type the same as in `REF.BAT`.

The first run on a Pi 4 boots to `C:\>`. `DIR` lists the card, and the colored `DIR` and `H` work.
The status line does not show: the boot log's letters are about twice as tall as the prompt's, so
the frame is at 1 time, and the display is taken to be 640 by 480. `config.txt` then held
`hdmi_force_hotplug=1`, `hdmi_group=1` and `hdmi_mode=16`. It now adds
`hdmi_ignore_edid=0xa5000080` and `disable_overscan=1`; with them the Pi 4 shows 1920 by 1080 and
the status line. Key
repeat, replugging the keyboard and the power-cut save pass.

On the Pi 4, at the `C:\>` prompt at 1920 by 1080, the X16 runs at 33%. A frame takes, in
milliseconds: `core` 13.5, `draw` 6.3, `wait` 13.5, `copy` 16.3 and `swap` 0.1. The total is three
display frames. The work, `core`, `draw` and `copy`, is 36.1 ms against the 16.7 ms of one display
frame. `core` alone fits in one. Before the display was at 1920 by 1080, a pause of 2 s took 4 s.
`make -j16 TIMING=1` builds
`build/circle-timing/kernel8-rpi4.img`, 830,752 bytes, which measures this. Its status
line adds the display's size and five averages in milliseconds a frame: `core`, all the time outside
`host_frame`; `draw`, the scaling; `wait`, `WaitForVerticalSync`; `copy`, `SetArea`; and `swap`,
`SetVirtualOffset`. With no room above the frame, the line goes over the top of the frame.

`host_frame` now draws the X16 frame at 1 time and the firmware scales it. The
frame buffer is the display's size divided by the largest whole number that leaves room for the
frame: 960 by 540 on a 1920 by 1080 display, with the frame at 160,30 and the status line above it.
This replaces the scaling loops described above. It runs on the Pi 4: 960x540, `draw` 1.5, `wait`
10.4, `copy` 4.7 and `swap` 0.2. `core` is 30.2 to 33.1 in that run, against 13.5 before, with the
X16 idle, on a USB-C cable that left the Pi low on power. With another cable `core` is 13 to 14. The
firmware lowers the CPU's clock on low voltage; 1500 MHz against 600 MHz fits the change in `core`,
and is not yet measured. A high `core` on the Pi 4 sends the test to the cable first. The timing
kernel now adds the measured clock, the temperature and the firmware's throttle flags to the line,
built and not yet run. With a good supply the line must show about 1500 MHz, flags 0 and `core` near
13.5. The kernel images are 828,640 (Pi 4), 791,248 (QEMU), 808,848 (Pi 3B) and 828,736 (Pi 4,
`TIMING=1`) bytes. The SD card holds the timing kernel from before the clock was added.

The copy to the frame buffer now runs in the background, built for the Pi 4 and not yet run.
`host_frame` waits for the vertical sync, shows the buffer that the last call filled, and starts the
copy of the new frame with `SetArea`'s completion routine. The core goes on while the DMA runs.
There are three buffers, so the copy never writes to the buffer on the display or the one it just
left. A frame shows one display frame later than before. `copy` in the status line is now the time
to start the copy and any wait for the last one to end. On the Pi 4 at 1920 by 1080 with a good
supply, `copy` must be well under 4.7, and the speed must rise. `core`, `draw` and `copy` together
must stay under 16.7 ms for full speed. The picture must not tear or flicker, and the status line
must stay steady. The kernel images are 828,656 (Pi 4) and 830,800 (Pi 4, `TIMING=1`) bytes.
`build/card` holds the new `kernel8-rpi4.img`; its no-YM kernel is from before this step. The 32 GB SD
card holds both new kernels and boots the timing one. The QEMU, Pi 3B and `NOYM=1` kernels are not rebuilt.

On the Pi 4 at the `C:\>` prompt, the timing kernel with the background copy runs at 97%: 960x540,
`core` 13.5, `draw` 0.9, `wait` 2.5, `copy` 0.0, `swap` 0.1, 1500 MHz, 57 C, flags 0. The work is 14.5
ms of the 16.7 ms display frame. The likely cause of the missing 3% is a few frames that pass 16.7 ms
and then wait for the next vertical sync; it is not measured. Tearing is not yet reported.

The display now runs on core 1, which replaces the background copy described above. On the Pi 4 at
1920 by 1080 the timing kernel runs at full speed: `core` 13.4, `draw` 1.0, `rest` 2.3, `copy` 3.9,
`wait` 9.5, `swap` 0.1, `shown` 298, 1500 MHz, 62 C, flags 0. A pause of 2 s takes 2 s. `core` no
longer holds the wait in `host_delay`; `rest` is that wait, the time to spare on core 0. `copy`,
`wait` and `swap` are core 1's. `shown` counts the frames shown since the last line, about 5 s.
Tearing while `DIR` scrolls is not yet reported. The kernel images are 832,192 (Pi 4), 832,320
(Pi 4, `TIMING=1`), 810,384 (Pi 3B) and 794,848 (QEMU) bytes. The Pi 3B and QEMU kernels are built
and not yet run. The `NOYM=1` kernels without `TIMING=1` are from before this step, and so are the kernels in
`build/card3`. `build/card` and the 32 GB SD card hold the new Pi 4 kernels.

The Pi 4 kernel with `NOYM=1 TIMING=1` is `build/circle-noym-timing/kernel8-rpi4.img`, 832,320 bytes.
The 32 GB SD card holds it as `kernel8-rpi4-noym-timing.img`. It has no HDMI sound. On the Pi 4 at the `C:\>`
prompt it shows `core` 13.1 and `rest` 2.5, against 13.4 and 2.3 with the YM2151. The idle YM2151
costs about 0.3 ms a frame. Its cost while it plays notes is not measured.

Sound over HDMI, PLAN phase 8 steps 1 to 3, runs on the Pi 4: `BEEP` sounds and `gaps` stays at 0. The kernel images are 850,048
(Pi 4), 850,176 (Pi 4, `TIMING=1`), 830,528 (Pi 3B) and 818,880 (QEMU) bytes. `build/card` and the
32 GB SD card hold the new Pi 4 kernel and `config.txt`. The Pi 3B and QEMU images are from before the
"Safe to turn off the Pi" line below. The status line of a
`TIMING=1` kernel now shows `gaps`, the times the sound ran dry since the X16 started, in place of
the frame buffer's size. The test: `BEEP` at the prompt plays 880 Hz for about 0.1 s with no click,
and `gaps` stays at 0 at full speed.

`SHUTDOWN.COM` for 6502DOS is in `C:\dev\6502DOS\src\dos\SHUTDOWN.UXB` and
`C:\dev\6502DOS\card\sys\SHUTDOWN.COM`, 1,670 bytes. It counts
down 30 seconds first, and any key stops it. `-NOW` does not count. It powers off the X16
through the SMC. The core then closes `SD.IMG` and calls `exit`. `finish` in `host/circle/kernel.cpp`
runs from `exit` and writes "Safe to turn off the Pi. Shift+Ctrl+Escape restarts it." on the status line. On a
`TIMING=1` kernel the timing numbers follow it. The last picture stays on the screen.

On the Pi 4 the version before the countdown shut down, and a saved file was still there after the
power was cut. The countdown is built and not yet run. The `SD.IMG` on the 32 GB SD card holds it
in `C:\sys`. `payload/6502DOS.IMG` has no `SHUTDOWN.COM`. That card's `SD.IMG` also
holds the user's own files, so never overwrite it with the payload's copy, and back it up from the
card before each change. `build/card-backup/SD-2026-12-23-b.IMG` is the image from before the
countdown, with the user's files. `build/card-backup/SD-2026-12-23.IMG` is the image from before `SHUTDOWN.COM`
and the user's later files. The test: `SHUTDOWN` counts down on one row, a key stops it, and with no
key the X16 powers off after 30 s.

PLAN phase 6 is done. The X16's card stays an image file,
`SD.IMG`. On scratch folders the script made a Pi 4 and a Pi 3B card, updated the Pi 4 card with its
`SD.IMG` unchanged, and refused a fixed drive, an empty drive letter, a folder that is not a card and
a card for the other Pi. A new card takes 1.4 s in a folder. `CARD M: -timing` updated the 32 GB SD card in 0.6 s and kept its
`SD.IMG`. The card is not yet booted since. No new card is made on a real drive yet.

The reset key, the USB mouse, the saved clock, the NVRAM file, the timing split and `x16bm.txt` are built
and not yet run. The images are 867,904 (Pi 4), 868,096 (Pi 4, `TIMING=1`), 848,368 (Pi 3B) and 836,720
(QEMU) bytes. The `NOYM=1` images, `build/card` and `build/card3` do not have them. The 32 GB SD card
boots the new timing kernel and holds `x16bm.txt`, set to `6502DOS.ROM`, and `X16.ROM`. Its
`kernel8-rpi4.img` is the one from before these, to go back to: `config.txt`'s `kernel=` line picks it.

Windows logged event 51 for the card reader on 2026-12-23 at 8:11, 8:26 and 8:44, the last as the card went in. No write was under way then
from here. Every file on the card read back right after it, and `chkdsk` finds no problem. The cause is
not known; pulling the card without ejecting it can give this event.

The status line of a `TIMING=1` kernel shows, in milliseconds a frame, `cpu`, `vera` and `sound` in place
of `core`. `vera` is the drawing of VERA's lines, and `sound` the sound chips and the mixing. `cpu` is the
rest: the 65C02, the VIAs, the X16's card and `host_poll`. The line starts at the speed.

The tests:

- Shift+Ctrl+R at the prompt and in a running program boots 6502DOS again, and typing works after it.
- In `MOUSE.PRG`, in the X16's BASIC, the USB mouse moves the pointer the right way, and its buttons
  and wheel work. It still works after it is unplugged and plugged in again. 6502DOS has no mouse
  driver, so no 6502DOS program can test it.
  On the PC, `MOUSE.BAS` reaches all four corners with `-capture`. Without it the pointer can stop
  short: only movement inside the window counts, and the two pointers start in different places.
- The date and time set with 6502DOS are there again after `SHUTDOWN` and a power cycle, and after a
  power cut a few seconds later.
- `cpu`, `vera` and `sound` at the prompt and while `BEEP` or a tune plays.
- The boot menu lists `6502DOS.ROM` and `X16.ROM`. A number key boots that ROM, Enter boots the one in
  `x16bm.txt`, and so does no key in 10 seconds.
- `X16.ROM` boots to BASIC and reads the card. The NVRAM needs that ROM: 6502DOS does not use it.
- The programs in `samples/`, in the X16's BASIC.

On the Pi 4 the boot and the reset key pass. `X16.ROM` boots to BASIC, and `SOUND.PRG` loads from the
X16's card and runs to its last line, `CHORD`. It sounds right. The timing
line reads the same at the BASIC prompt and while `SOUND` runs: `cpu` 11.2, `vera` 3.5, `sound` 0.4,
`draw` 1.2, `rest` 0.3, `gaps` 0, 1500 MHz, 72 to 73 C, at full speed. The line is longer than
the 120 characters that fit, so its end is cut off and the throttle flags do not show.

On the user's monitor the 1920 by 1080 picture is squeezed sideways. In the photos the panel's shape
is near 5:4. The Linux appliance filled it because its `X16_DISPLAY=widescreen` stretches the X16's
frame over the whole signal. The 32 GB card's `config.txt` now holds `hdmi_group=2` and
`hdmi_mode=35`, DMT 1280 by 1024, and the frame fills the panel's width, with sound. The card's
`config-1080p.txt` is the file from before. The frame buffer is 640 by 512.
The status line then holds 80 characters.

The user reports that the NVRAM works on the Pi 4.

`MUSIC.PRG` plays the YM2151 and sounds fine to the user, but the X16 runs at 99%: `cpu` 11.2, `vera`
3.5, `sound` 1.0, `draw` 1.1, `rest` 0.0, `gaps` 10. Core 0 has no time to spare. PLAN phase 8a
moves VERA's line drawing to core 2; its design is in PLAN section 3.

Phase 8a, step 1 is built: in `core/video.c`, `vram_write` does every write to `video_ram` but the
fill in `video_reset`. The PC build and both Pi 4 kernels have it: 715,027, 868,384 and 870,624
(`TIMING=1`) bytes, the same sizes as before the step. The Pi 3B, QEMU and `NOYM=1` kernels do not have
it, and neither does the 32 GB SD card. The test: on the PC, 6502DOS in `BM.BAT` draws as before, and so
does `BM.BAT -rom build\rom\X16.ROM -bas samples\SPRITES.BAS -run`. `-prg` does not work in this build,
which has no host file system. No program in `samples/` uses VERA's FX, so its writes are not covered.

Phase 8a, step 2 is built and passes on the PC: 6502DOS, `SPRITES`, `MOUSE` and the reset. `make -j16 DRAW=1` builds `build/x16bm-draw.exe`, 717,152
bytes, with its objects in `build/obj-draw`. `core/draw.h` holds the queue, the messages and the
drawing's copy of the state. `video_draw` in `core/video.c` applies the messages, and `host_draw_wake`
in `host/sdl/display.c` calls it on the same thread. `core/draw_names.h` and `core/draw_names_end.h`
rename the state around the drawing code. Without `DRAW=1` the calls act at once, and the PC build and both Pi 4
kernels keep their sizes. The Pi's `Makefile` has no `DRAW` yet. The test: `set EMU=build\x16bm-draw.exe`
in the command window, then `BM.BAT` as for step 1, with `SPRITES.BAS` and `MOUSE.BAS`; the picture is
the same as without it, and Shift+Ctrl+R works. No program in `samples/` tests raster effects or
sprite collisions.

Phase 8a, step 3 is built and passes on the PC. `make -j16 CHECK=1` builds `build/x16bm-check.exe`, 718,742
bytes, with its objects in `build/obj-check`. It is the `DRAW=1` build with `X16BM_CHECK`: after each
frame `draw_check` in `core/draw.h` compares the two copies of the state. The console window shows
"Draw check: 1 frames, 0 with a difference", then a new count each 600 frames. The first difference
in the video memory, the palette, the sprites, the layers or the composer gives one line with its
address and both bytes. The other builds keep their sizes. To run it: `set EMU=build\x16bm-check.exe`,
then the same programs as for step 2; each count line ends in "0 with a difference". 6502DOS at its
start, `SPRITES`, `MOUSE` with no mouse input, and a program with FX cache writes to the palette's and
the sprites' addresses, layer writes, a VERA reset and `RESET` each ran 2,400 frames with no
difference. A build with a wrong palette message logs it. The check does
not cover the picture, the sprite collisions or the order of the messages within a frame.

Phase 8a, step 4 is built and passes in QEMU, not yet run on a Pi. `host_draw_start` in `host/circle/video.cpp` holds the
set-up for the first frame, which `host_frame` did in its first call. `video_update` calls it on core 0
before each frame, and only the first call does anything. On the Pi `host_audio_open` makes that call. On the PC it does nothing. The Pi 4 kernels are
868,480 and 870,720 (`TIMING=1`) bytes. The Pi 3B, QEMU and both Pi 4 `NOYM=1` kernels have it;
the Pi 3B and QEMU `NOYM=1` kernels do not. In QEMU the log gives way to the X16's picture and Shift+Ctrl+R
restarts it.
The 32 GB SD card holds both of step 4's Pi 4 kernels. The test on the Pi 4: the boot text gives way to the X16's picture, with
the status line above it, as before, and Shift+Ctrl+R works.

Phase 8a, step 5 is done: the user reports that all its tests pass on the Pi 4. `make DRAW=1` in `host/circle` builds
`build/circle-draw/kernel8-rpi4.img`, 872,624 bytes, and with `TIMING=1`
`build/circle-draw-timing/kernel8-rpi4.img`, 873,168 bytes. `DRAW=1` also works with `PI3=1` and `QEMU=1`.
In these kernels core 2 runs `DrawRun` in `host/circle/video.cpp`, which calls `video_draw` and sleeps
until `host_draw_wake` sends an event. The Pi 4 kernels in which core 0 draws are
868,480 and 871,072 (`TIMING=1`) bytes.
With `DRAW=1`, `vera` and `draw` in the timing line are core 2's times. `cpu` is what is left of the whole
time between two status lines, in every `TIMING=1` kernel. While `MUSIC` plays on the Pi 4 the line shows `cpu` 11.1,
`vera` 3.5, `sound` 1.0, `draw` 1.3, `rest` 4.5, `gaps` 0 and `copy` 4.1. That `cpu` holds core 0's wait
for core 2.
In `core/draw.h` the queue's positions have a cache line each. On the PC, with `video_draw` on a second
thread, that gives `SPRITES` 277 frames a second in place of 235, and `MUSIC` 258 in place of 253.
In QEMU the `DRAW=1` kernels start 6502DOS and run `DIR`, Shift+Ctrl+R restarts it, `SPRITES` runs from the X16's
card, and `POWEROFF` in the stock ROM ends with "Safe to turn off the Pi". The test host's
frames are the same in the normal build, `DRAW=1`, `CHECK=1`, the threaded build and a queue of 64
messages, for 8 runs of random VERA writes, `SPRITES`, `MUSIC`, raster effects and sprite collisions.

`build/VERANDA.IMG` starts to Veranda's desktop in `build/x16bm.exe`, at 8 and at 10 MHz. On the Pi 4 at 10 MHz the
desktop shows, the mouse works, and the line above the frame has no percentage once the desktop is up. While Veranda
starts it shows about 89%, and the sound stutters. The image's files match the release's
zips, read back with `mksd.py`'s reader and with 7-Zip. Veranda needs a mouse. Its network programs need the TexElec
card of `docs/NETWORK.md`, which the PC build has with `-serialcard`. The tests still to do:

- On the PC, `BM.BAT -rom build\rom\X16.ROM -sdcard build\VERANDA.IMG -capture`. In BASIC, `DOS"CD:VERANDA"`, then
  `BOOT`. The mouse and a program from `/VERANDA/APPS` work. Veranda > Shut down... ends it.
  The run writes to the image itself, not to a copy.
- On the Pi 4, a program from `/VERANDA/APPS`, one with sound, and Veranda > Shut down... In BASIC, `DOS"CD:VERANDA"`,
  then `BOOT`. On a `TIMING=1` kernel, the speed stays at 100% and `gaps` at 0.

PLAN phase 10, step 1 has its last setting: `keyboard=` in `x16bm.txt` names the X16's keyboard layout, one of the
28 names that the stock ROM's `KEYMAP` takes. It works on the Pi 4: with `keyboard=DE-DE`, the Y key in BASIC types Z.
The kernel puts the layout's place in the
core's `keymap`, which the ROM reads from `$9FBD` when it starts. The images are 1,437,984 (Pi 4), 1,440,656 (Pi 4,
`TIMING=1`), 1,410,160 (Pi 3B) and 947,632 (QEMU) bytes. `build/card-keyboard/x16bm.txt` is for the test and has
`keyboard=DE-DE`. `build/card-x16/x16bm.txt` is the same file with `keyboard=ABC/X16`, and is on the 32 GB SD card.

The ROM takes the layout from the NVRAM first, and from `$9FBD` when the NVRAM has none. The X16's `MENU` saves one
there, and the 32 GB SD card has an `NVRAM.BIN`. 6502DOS decodes the keys itself, in a US layout.

The test still open, on the Pi 4: with `keyboard=XX`, the text above the boot menu says "cannot use keyboard=XX".

`x16bm.txt` can give a ROM a card image of its own: `card.X16.ROM=VERANDA.IMG` is the card when the X16 boots
`X16.ROM`. Every other ROM uses `card=`, and so does this one when its image does not open. Up to 9 ROMs can have such
a line. `SettingCard` in `host/circle/settings.cpp` takes the ROM and returns its card. It works on the Pi 4 for `VERANDA.ROM`. The images
are 1,437,456 (Pi 4), 1,440,128 (Pi 4, `TIMING=1`), 1,409,632 (Pi 3B) and 947,168 (QEMU) bytes, and hold the two fixes
of the restart key below. `build/card-roms/x16bm.txt` has `rom=6502DOS.ROM`, `card=SD.IMG`,
`card.X16.ROM=VERANDA.IMG` and `speed=10`.

`build/X16.IMG` is the X16's standard SD card with XFMGR2 and the programs of `samples/` on it, 337,265,664 bytes and
4,610 files. `tools/mkx16card.py -xfmgr C:\dev\CmdrX16\dos_tools\XFMGR2\release\XFMGR-197.ZIP` makes it. 7-Zip finds
no fault in it. It has 73,138,176 bytes free and the label `X16 CARD`. `build/X16.IMG.bak` has the same files and the
label `6502DOS`. `LOAD"/X16BM/SOUND.PRG"` loads one of the samples. The download
stays as `build/sdcard-main.zip`, and `-zip` uses it again.

The script asks whether to download Veranda. After a y, it adds the folders `VERANDA` and `DOCUMENTS` of
Veranda's newest release and of its Shop programs, 156 files, and the image has 4,766 files and 64 MB free. `build/X16.IMG`
is without them: for the tests, the X16 and Veranda each keep an image of their own. On a card with both, `DOS"CD:VERANDA"`, then `BOOT`, starts Veranda; no run of it from that card is done yet.

The 32 GB SD card has the image from before the script. It has the same files without `/X16BM`. The standard card's files are
`sdcard_root` of `github.com/cx16forum/sdcard` at `8a17146`, which has no releases. `C:\8bitProgramming\x16_sdcard` is a
clone of it. XFMGR2 is build 197, from `C:\dev\CmdrX16\dos_tools\XFMGR2\release\XFMGR-197.ZIP`, laid out as its installer
does it: `/XFMGR` and the launcher `/XT`. That image comes from the folder `build/x16-card` with
`tools/mksd.py build/x16-card build/X16.IMG --sectors-per-cluster 8 --clusters 81920`. 7-Zip reads every file back
the same.

**Trap.** Git on this PC gives text files CRLF line ends in a clone. The files of `build/x16-card` come from
`git -c core.autocrlf=false -c core.eol=lf archive HEAD sdcard_root`, which keeps them as they are in the repository.

The licence of that collection allows a download for one's own use on an X16 or the official emulator. It does not allow
its programs in another collection. `X16.IMG` stays out of git and out of a release.

`build/card-x16/x16bm.txt` has `card=SD.IMG`, `card.X16.ROM=X16.IMG` and `card.VERANDA.ROM=VERANDA.IMG`. The 32 GB SD
card has that file and the kernel of the fix below, sent over Wi-Fi. Its `kernel8-rpi4.img.bak` is the kernel with
`keyboard=` and without the fix, and its `x16bm.txt.bak` is `build/card-speed8/x16bm.txt`.

`X16.IMG` went to the Pi twice. Each time all of it was sent in 240 s, and 19 s later the PC's connection broke off
with error 10054. A likely cause is `same` in `host/circle/receive.cpp`. It reads the whole file back from the card and
gives the network no time, so the PC gets no answer and gives up. The image is on the card all the same, and
`X16.IMG.bak` is probably a second copy. The boot text says "Cannot open X16.IMG" when it is not there.

On the Pi 4, `X16.ROM` in the boot menu starts with `X16.IMG`, and `LOAD"/XT"`, then `RUN`, starts XFMGR2.

The fix is on the card and not yet tested. `same` calls the scheduler's `Yield` after each 64 KB, and `tools/send.py` waits one
second more for each MB of the file. The images have the sizes of the `keyboard=` build.

The test still open: `tools/send.py` sends `build/X16.IMG` to the Pi 4 and ends with "saved and checked".

A copy of a ROM under another name is one more line in the boot menu, with a card of its own. `build/card-menu` holds
`VERANDA.ROM`, a copy of `X16.ROM`, and an `x16bm.txt` with `card=SD.IMG` and `card.VERANDA.ROM=VERANDA.IMG`. The menu
then has 6502DOS, X16 and Veranda. The 32 GB SD card has the two files, sent over Wi-Fi. Veranda starts by itself when the
image's top folder has Veranda's `AUTOBOOT.X16`. Veranda writes that file: in Preferences, the button on the row
"Desktop, at power on" set to Veranda, Save, then close Preferences. The same file from BASIC is the program
`10 DOS"CD:/VERANDA":BOOT`, saved in the top folder as `AUTOBOOT.X16`. The stock ROM loads
`AUTOBOOT.X16` at each start and goes to BASIC when the load fails. On the Pi 4, `VERANDA.ROM` in the boot menu starts
Veranda's desktop with nothing typed.

**Trap.** 6502DOS on a card image without `C:\sys\ROMSHELL.COM` stops with "Cannot run C:\sys\ROMSHELL.COM".
`VERANDA.IMG` does not have the file.

The tests still open, on the Pi 4, with that kernel and `build/card-menu/x16bm.txt`:

- `6502DOS.ROM` in the boot menu gives the shell, and `DIR` lists the files of `SD.IMG`.

The restart key has two fixes, built and not yet run: the trap about `$9FB7` above, and Shift+Ctrl+Escape after a power
off. The images are 1,437,328 (Pi 4), 1,440,016 (Pi 4, `TIMING=1`), 1,407,456 (Pi 3B) and 946,976 (QEMU) bytes. The
tests, on the Pi 4:

- In Veranda, open About this X16 and close it. Shift+Ctrl+R restarts the X16. After the same in a new start of
  Veranda, Shift+Ctrl+Escape restarts the Pi.
- Veranda > Shut down... shows the line about Shift+Ctrl+Escape above the frame, and the key restarts the Pi.

With the `speed=` kernel, after Veranda, the user reports that Shift+Ctrl+Escape does nothing and that the boot menu
reads no key. The user found the cause of the second: a wireless mouse. Without that fault the menu reads keys.

PLAN phase 10, step 1 has its fourth setting: `speed=` in `x16bm.txt` is the speed of the X16's CPU in MHz, a whole
number from 1 to 10. The kernel gives it to the core as `-mhz`. It runs on the Pi 4. The images are 1,437,232
(Pi 4), 1,439,920 (Pi 4, `TIMING=1`), 1,407,360 (Pi 3B) and 946,944 (QEMU) bytes.

**Trap.** The emulated SD card is busy for 10 SPI clocks a byte at 12.5 MHz, which is 0.8 CPU cycles for each MHz of
the CPU. The stock ROM's fast read loop, in ROM bank 3 at `$E64A`, takes a byte every 9 cycles and does not check, so it
gets wrong bytes above 11 MHz. 6502DOS's fast loop takes 12 cycles and holds to 15 MHz. Both have a slow loop
that waits, and 6502DOS's writes wait. `MAX_SPEED` in `host/circle/settings.cpp` is 10. The core's `-mhz` takes up to 40.

At 8 MHz `MUSIC` gives `cpu` 11.1 and `snd` 1.0. By that, 10 MHz takes about 14.9 ms of the 16.7 ms in a frame. This is
an estimate.

The 32 GB SD card has `VERANDA.IMG`. `build/card-veranda/x16bm.txt` has `rom=X16.ROM`, `card=VERANDA.IMG` and
`speed=10`. `build/card-speed/x16bm.txt` has `rom=6502DOS.ROM`, `card=TEST.IMG` and `speed=10`. `tools/send.py` took
49.0 s for `VERANDA.IMG`.

On the Pi 4 with `speed=10`, `MUSIC` sounds clean, and the line above the frame is "Commander X16" with no percentage.
The boot text "The X16 runs at 10 MHz" gives way to the X16's picture too fast to read.

In the X16's BASIC, `T=TI:FOR I=1 TO 20000:NEXT:PRINT TI-T` prints 143 on the Pi 4 with `speed=10`. On the PC,
`build/x16bm.exe` prints 142 with `-mhz 10` and 178 with `-mhz 8`.

The test still to do, on the Pi 4: with `speed=12` the text above the boot menu says "cannot use speed=12", and the
timing line prints about 178.

The kernel tells the firmware that the Pi is about to restart. `RestartPi`, in `kernel.cpp`, sends the mailbox tag
`RPI_FIRMWARE_NOTIFY_REBOOT`, `0x00030048`, and restarts the Pi. Shift+Ctrl+Escape, the X16's hard reboot and the end
of a file transfer call it. It works on the Pi 4 with Shift+Ctrl+Escape. The images are 1,435,104 (Pi 4), 1,437,856
(Pi 4, `TIMING=1`), 1,407,344 (Pi 3B) and 946,864 (QEMU) bytes. The 32 GB SD card has the kernel, and the one with
`sound=` from before as `kernel8-rpi4.img.bak`.

It is for a noise in the headphone jack. Without the tag, speakers in the jack crackle while the Pi restarts, with
`sound=jack` and with `sound=hdmi`. With the tag they do not. The noise stops before the first text on the screen.
When the Pi gets power, the jack is quiet. The likely cause is the Pi 4's boot EEPROM. `rpi-eeprom-update` says
that its SPI pins are shared with the analog audio. A Raspberry Pi engineer writes that without the audio's power
regulator turned off, there is noise when the ROM reads the EEPROM (`github.com/raspberrypi/firmware/issues/1443`). Linux sends the tag before each
restart. No page says that the tag turns the regulator off.

`gpio=40,41=op,dl` in `config.txt` does not help. The 32 GB card's `config.txt` does not have that line, and its
`config.txt.bak` does. `build/card-restart/config.txt` is the same as the card's `config.txt`.

The test still open, on the Pi 4:

- After a file transfer the Pi restarts as before.

PLAN phase 10, step 1 has its third setting: `sound=` in `x16bm.txt` picks HDMI or the headphone jack, which is
also PLAN phase 8, step 4. Both work on the Pi 4. The images are 1,435,056 (Pi 4), 1,437,808 (Pi 4,
`TIMING=1`), 1,407,296 (Pi 3B) and 946,816 (QEMU) bytes. `build/card-sound/x16bm.txt` has `sound=jack` and
`card=SD.IMG`. The 32 GB SD card has `x16bm.txt` with `sound=hdmi`, and the jack's settings as `x16bm.txt.bak`.

The test still open, on the Pi 4:

- On a `TIMING=1` kernel with `sound=jack`, `gaps` stays at 0.

PLAN phase 10, step 1 has its second setting: `card=` in `x16bm.txt` names the X16's card image. It works
on the Pi 4. The images are 1,427,984 (Pi 4), 1,430,656 (Pi 4, `TIMING=1`), 1,398,160 (Pi 3B) and 937,680
(QEMU) bytes.

`build/card-test` holds two files for the test. `TEST.IMG` is `SD-2026-12-23-g.IMG` with `RESTART.COM` in `SYS`,
and `RESTART.PRG` and `GAMEPAD.PRG` in `X16`. `x16bm.txt` has `card=TEST.IMG`. The 32 GB SD card
has `TEST.IMG` too.

On the Pi 4, with `card=TEST.IMG`, `RESTART` in 6502DOS and `RESTART.PRG` in the X16's BASIC each bring the boot
menu back. The card's own `SD.IMG` holds the two now too. `build/card-backup/SD-2026-12-24.IMG` is that image from
before them.

The tests still open, on the Pi 4:

- With a name that is not on the card, the log says "Cannot open", and the X16 uses `SD.IMG`.
- With no `card=` line, the X16 uses `SD.IMG`.

PLAN phase 10a, step 3 is built: Shift+Ctrl+Escape and the X16's hard reboot restart the Pi,
and R says what to do about a country code that the Wi-Fi chip does not know. The images are 1,427,824 (Pi 4),
1,430,512 (Pi 4, `TIMING=1`), 1,397,952 (Pi 3B) and 937,472 (QEMU) bytes.

`samples/RESTART.BAS` sends the hard reboot from BASIC. `RESTART.COM` for 6502DOS does the same. It is in
`C:\dev\6502DOS\src\dos\RESTART.UXB` and `C:\dev\6502DOS\card\sys\RESTART.COM`, 1,165 bytes. It does not count
down.

On the Pi 4, Shift+Ctrl+Escape in 6502DOS and `I2CPOKE $42,1,1` in the X16's BASIC each bring the boot menu
back, and the X16 boots and takes keys after them.

The tests still open, on the Pi 4:

- A file saved just before a restart is still there after it, and the clock goes on from the restart's time.
- With `country=UA` in `wpa_supplicant.conf`, R says that the chip does not know the code. With `country=XX` it
  says that the settings have no country code.

PLAN phase 10a, step 2 is done: the boot menu's R uses the Pi's own Wi-Fi when the card has a
`wpa_supplicant.conf`. On the Pi 4 it joins the network and shows its address. `SEND.BAT` sends the kernel to it in
1.1 s, and the Pi saves the file with the right CRC. QEMU has no Wi-Fi. The images are 1,425,280 (Pi 4), 1,428,032
(Pi 4, `TIMING=1`), 1,397,504 (Pi 3B) and 937,392 (QEMU) bytes. The Wi-Fi adds 448 KB, and nothing to the QEMU
kernels. The 32 GB SD card boots the new `kernel8-rpi4.img`, which has the gamepads too, and holds the three
files in `firmware` and `wpa_supplicant.conf`, which the user has filled in. That file holds a password: do not
read it, copy it or write over it. The card's `SD.IMG` has `GAMEPAD.PRG` in the folder `X16`.
`build/card-backup` holds the kernel and the `SD.IMG` from before, `kernel8-rpi4-static.img` and
`SD-2026-12-23-g.IMG`.

On the Pi 4 the Pi restarts by itself after `SEND.BAT`, and Escape on the R screen restarts it. R reaches "Ready"
again after a restart with the power left on. A number key in the menu boots the X16 as before.

The chip takes only the country codes in its `.clm_blob`. The Pi 4's has 117 countries, with `GB`, `US` and most of
Europe, but not `UA`, `RU` or `BY`. A code it lacks logs `cmd 263 error status -2` and `wlcmd error`.

A wrong password logs "4-Way Handshake failed - pre-shared key may be incorrect". A line of the `.conf` file that
does not parse shows on the screen as it is, which can be the password. `Invalid country code` and `no firmware
for chipid` name the other two likely faults. On a Pi 3B the chip needs `brcmfmac43430-sdio` files, which are not
downloaded.

PLAN phase 10a, step 1 is built: the boot menu's R receives files from the PC, and `SEND.BAT` sends them. All ten
Pi kernels have it. The images are 977,200 (Pi 4), 979,888 (Pi 4, `TIMING=1`), 946,992 (Pi 3B) and 937,392 (QEMU) bytes,
93 to 104 KB more than before, for Circle's TCP/IP. The user has no switch, so the Pi 4's Ethernet port stays
untested.

It passes in QEMU, in a test kernel with the two changes in the trap on QEMU's network above. There
`SEND.BAT` sends the Pi 4 kernel, a ROM, an empty file, a file of 4 MB and four others. They are the same on
the card image, the other files there are unchanged, and the kernel restarts. A wrong CRC, a transfer that breaks off, a PC
that goes silent for 10 s, a folder's name and names the card does not take each give their message and leave
the old file in place. Escape restarts the Pi with and without a network and does nothing during a transfer.
In the menu, a number key and no key boot as before.

On the Pi 4 without a network, R shows "Waiting for the network", and Escape restarts the Pi.

PLAN phase 9, step 1 is built: the Pi kernels take USB gamepads. It passes in QEMU. On the
Pi 4 the USB joystick of THEC64 Mini works: up, down, left, right and two buttons. The table in `joystick.cpp` has no
row for it. The user's own pad, below, is not yet run on a Pi. The images are 873,024 (Pi 4), 875,712 (Pi 4, `TIMING=1`), 853,504 (Pi 3B) and 843,968
(QEMU) bytes. All ten kernels have it.

`samples/GAMEPAD.BAS` tests the pads. It draws a pad for ports 1 and 2 and for the keyboard joystick, `JOY(0)`.
A button is reversed while it is down and stays green once it has worked. After the twelfth, "ALL 12 WORK"
shows. It runs in QEMU in the stock ROM's BASIC. There a script outside the project plays the pad, on QEMU's
device `usb-redir`. All 12 buttons work for the user's model, for the same with two axes and no hat, for a pad
with no row in the table, for an Xbox 360 pad that sends the 14 bytes Circle asks for and for a Switch Pro.
Two pads at once, a pad plugged in late and the boot menu with a pad work too. The listing also runs in the PC
core without a window, typed in with `-bas`. There Z and Enter light B and START in the KEYBOARD block.

The user's pad is a cheap SNES-style one, USB `0810:e501`, "usb gamepad". SDL and RetroArch give the same
order for its buttons: X, A, B and Y are 0 to 3, L is 4, R is 6, SELECT 8 and START 9. The D-pad is the axes X
and Y. The pad's own report descriptor is not read yet. `joystick.cpp` takes the first two axes of the report
for X and Y. When the D-pad does nothing on the Pi, look at the descriptor first. The tests:

- On the PC, `BM.BAT -rom build\rom\X16.ROM -bas samples\GAMEPAD.BAS -run`. With no pad, the KEYBOARD block
  lights up for the arrow keys, Enter (START), left Shift (SELECT), Z (B), X (A), A (Y), S (X), D (L) and C
  (R). With the pad in the PC, the PORT 1 block lights up. No pad has been tried with `host/sdl/joystick.c`
  before.
- On the Pi 4, in the X16's BASIC, `GAMEPAD.PRG` from the X16's card. Each button lights its own label in the
  PORT 1 block, up to "ALL 12 WORK". Unplugged, the block shows "NO PAD". Plugged in again, the pad works.

`samples/PADTEST.UXB` tests the pads in 6502DOS 0.1.5 and later, with `VERA.JOY`. It shows pads 1 to 4, each with the value of `JOY`,
in the colors of `GAMEPAD.BAS`. Esc ends it. The Pi has ports 1 and 2, so pads 3 and 4 show "No pad" there.

- It is UXCBASIC, so `tools/mkbas.py` leaves it out, and it is not in `payload/6502DOS.IMG`. This makes `PADTEST.PRG`, which is
  `PADTEST.COM` under its other name:
  `python C:\dev\6502DOS\UXCBASIC\pyuxc\pyuxc.py -I C:\dev\6502DOS\lib -o build\samples samples\PADTEST.UXB`
- `build/samples/PADTEST.COM` is made, 2,307 bytes. `sd-tools\sdtools.py` with `-6502dos -tests` puts the same file on a card, in
  `\X16BM`.
- It passes on the PC with pads made up in a build of the core: held, released, unplugged, plugged in again, an NES pad, and all 12
  buttons on pads 1 and 4. On the Pi 4 it works with the USB joystick of THEC64 Mini, by the user's report.

`CARD.BAT` keeps the card's own screen mode. On scratch folders the user's `config.txt` stays as it is byte for
byte, and `-timing` changes only its `kernel=` line. Without both mode lines the card gets the project's
mode. The script is not yet run on the 32 GB SD card since. The test: `CARD M:` prints "kept the screen mode in
config.txt" and "same config.txt".

The static in the Pi 4's sound is fixed: the user reports that it is gone. The display is now set up before
the sound starts. The likely cause is the lost interrupt in the trap on `host/circle/audio.cpp` above. The
screen was cleared at the end of the X16's first frame, after the sound had started, with interrupts off for
an estimated 11 to 19 ms at 1280 by 1024. The cause comes from reading the code; it is not measured on the Pi.
By that estimate the fault can miss some starts. The user did not say how many starts the test had. All ten Pi
kernels are rebuilt, at the same sizes as step 7's. The 32 GB SD card boots the new `kernel8-rpi4.img`. Its
other kernels do not have the fix. `build/card-backup/kernel8-rpi4-step7.img` is the same kernel without it.
If static comes back, compare with `BM.BAT -rom build\rom\X16.ROM -bas samples\MUSIC.BAS -run` on the PC:
noise that is there too is the emulated YM2151's own.

Phase 8a is done. `MUSIC` holds 100% on the Pi 4 with `gaps` at 0 (step 6), and `CHECK=1` logs no
difference on the PC (step 3). With the fix for the static, the user reports that `DIR` in 6502DOS,
`SPRITES` and Shift+Ctrl+R are good on the Pi 4.

Phase 8a, step 7 is done: the Pi kernels draw on core 2 by default. `make` in `host/circle` builds
`build/circle/kernel8-rpi4.img` that way. `DRAW=0` gives the drawing back to core 0 and adds `-nodraw` to
the folder's name, as in `build/circle-nodraw-timing`. The PC build still needs `DRAW=1`; there the drawing
runs on the same thread. The images are 872,624 (Pi 4), 875,312 (Pi 4, `TIMING=1`), 853,088 (Pi 3B) and
841,504 (QEMU) bytes, and differ from step 6's `DRAW=1` images only in the build time they hold. With
`DRAW=0` the Pi 4 ones are 868,480 and 871,152 (`TIMING=1`) bytes. The `NOYM=1` kernels are rebuilt too.
Nothing builds into the folders with `-draw` in their names any more. `CARD.BAT` copies the new kernels.
`build/card` and `build/card3` do not have them. On the Pi 4 the user hears a little low static in the sound
of step 7's `kernel8-rpi4.img`. The 32 GB SD card also holds step 6's `kernel8-rpi4-draw-timing.img`, the same code as step 7's `TIMING=1` kernel.
No kernel with core 2's drawing has run on a Pi 3B.
**Trap.** `make` does not see a changed `DRAW` default. Run `make clean` first in a folder with older objects.

Phase 8a, step 6 is done: the user reports that all its tests pass on the Pi 4. The whole line shows at 100%
with `gaps` 0. `MUSIC` gives `cpu` 11.2, `stall` 0.0, `snd` 1.0, `rest` 4.5, `vera` 3.5, `draw` 1.2 and 40C.
`SPRITES` gives `cpu` 10.0, `stall` 0.0, `snd` 0.4, `rest` 6.2, `vera` 3.9, `draw` 1.2 and 44C. The timing line on the screen is, for example,
`100% cpu 11.1 stall 0.0 snd 1.0 rest 4.5 gaps 0 vera 3.5 draw 1.3 60C`. `snd` is the sound chips and
the mixing. `stall` is core 0's wait for core 2; only a kernel with `DRAW=1` shows it, and `cpu` no longer holds it.
A `!` after the temperature means that a throttle flag is set or that the flags cannot be read. With 99.9 for each time and
9999 gaps the line holds 78 characters. The log on the serial port gets the longer line, with `copy`, `wait`,
`swap`, `shown`, the clock and the flags. "Safe to turn off the Pi" takes the place of the speed, and
the end of that line is cut off at 80 characters.
In `core/draw.h`, `draw_drain` holds both of the queue's waits and times them.
The `TIMING=1` kernels are 875,312 (Pi 4, `DRAW=1`), 871,152 (Pi 4) and 844,176 (QEMU, `DRAW=1`) bytes; the
others keep their sizes. The 32 GB SD card holds the Pi 4 one with `DRAW=1`.

A test host with no window, outside the project, compared a hash of every frame, the CPU's state and
the X16's low memory between the normal build, `DRAW=1`, `CHECK=1` and `DRAW=1` with `video_draw` on a
second thread. They are the same for 6502DOS with `HELP`, `DIR`, `SPRITEEDIT` and a reset; for
`SPRITES`, `MOUSE`, `KEYS`, `SOUND` and `MUSIC`; for programs with FX writes, mid-frame raster effects
and sprite collisions; and for `-warp`. A queue of 64 messages gives the same. Without the wait at line
480, the collision test fails. The threads ran on an x86 CPU, which does not test the Arm's weaker memory order.

`render_sprite_line` in `core/video.c` reads a sprite's data through `video_space_read_range`, so data
that runs over the top of video memory goes on at address 0. Upstream reads past the end of
`video_ram` there, and the sprite's pixels and collisions depend on the variable that follows. What
the real VERA does there is not checked. The PC builds and both Pi 4 kernels have the change, at the
same sizes as step 4. The kernels on the 32 GB SD card, the Pi 3B, the QEMU and the `NOYM=1` kernels
do not. The test host gives the same frames for 28 runs of random VERA writes in the normal build,
`DRAW=1` and the threaded build, and with the memory after `video_ram` filled with a non-zero byte. With
that fill, the code before the change differs in 4 of 12 runs. A 64 by 8 sprite of 8 bits a pixel at
`$1FFE0` shows its first 32 pixels from there and the rest from address 0. `SPRITES` and the
collision test are the same in all builds.

At 1280 by 1024 the timing line covered the top 3 pixel rows of the X16's frame. Circle's
`GetCharHeight` counts 3 rows of underline space below the font's 16. `host/circle/video.cpp` now uses
`GetUnderline`, 16 rows, which fit above the frame. Both Pi 4 kernels are built with it and not yet
run: 868,384 and 870,624 (`TIMING=1`) bytes. The kernels on the 32 GB SD card have it.

`host/circle/bootmenu.cpp` is the boot menu. It shows only when the card's root holds two or more `.ROM`
files. Shift+Ctrl+R boots the same ROM again, without the menu. The menu is built and not yet run. The
32 GB SD card boots the timing kernel with it. With it the images are 868,384 (Pi 4), 870,624 (Pi 4, `TIMING=1`),
848,848 (Pi 3B) and 839,312 (QEMU) bytes. The four build side by side in 17.7 s. The kernel from before
the menu boots 6502DOS on the Pi 4.

`samples/` holds nine BASIC listings for the X16 ROM: `SOUND`, `MUSIC`, `MOUSE`, `KEYS`, `CLOCK`,
`NVRAM`, `SPRITES`, `GAMEPAD` and `RESTART`. `tools/mkbas.py build/rom/X16.ROM samples build/samples` turns them
into `.PRG` files. Their tokens match the ROM's handlers and turn back into the listings. `KEYS`, `CLOCK`
and `GAMEPAD` are not yet run on a Pi. The 32 GB card's `SD.IMG` holds all nine in the folder `X16`;
`LOAD"/X16/SOUND.PRG"` loads one.
`build/card-backup/SD-2026-12-23-c.IMG` is that image from before the folder.

Next: the timing split picks what moves to another core first.
These are for the Pi 3B, where core 0's work is not expected to fit in a frame. No Pi 3B is at hand
to measure it.

The user's 32 GB SD card, one FAT32 partition labelled `X16BM`, holds `build/card` without its no-YM
kernel, and three more kernels, `kernel8-rpi4-timing.img`, `kernel8-rpi4-draw-timing.img` and
`kernel8-rpi4-noym-timing.img`. Its `config.txt` boots `kernel8-rpi4.img`, and its `SD.IMG` is the user's; the `config.txt` in `build/card` boots `kernel8-rpi4.img`.
Every file read back from the card matches the PC's copy. Before it was formatted, both copies of
its file table were damaged and Windows logged disk errors for it, event 51. The cause is not known:
the card, the reader or the USB port. If the card fails again, test it in another reader first. The
8 GB card holds the kernels from before the display moved to core 1.

The user's tests on the Pi 4 pass: a held key repeats, the keyboard works after it is unplugged and
plugged in again, and a file saved in 6502DOS is there after a power cut.

PLAN phase 6, step 3 is built and works on the Pi 4: `host_file_write` in `host/circle/files.cpp` flushes
each write. The kernel images are 828,576 (Pi 4), 791,184 (QEMU) and 808,784 (Pi 3B) bytes. The
test: save a file in 6502DOS, wait for the prompt, cut the power, boot again; `DIR` must list the
file and `TYPE` must show it. In QEMU, ending the QEMU process stands for the power cut. The
Pi 4 kernels in `build/card`, with and without the YM2151, hold this step. The kernels in
`build/card3` lack it. The user's 8 GB SD card, one FAT32 partition labelled `X16BM`, holds a
copy of `build/card` for the Pi 4 test. The kernel holds the X16's card as the
image file `SD.IMG`; step 1, the choice between the image and a partition, is still the user's.

`build/` is not committed. If it is lost, `make -j16` in `host/circle`, with `PI3=1` for the Pi
3B and `NOYM=1` for no YM2151, rebuilds the kernel. `build/card` and `build/card3` are rebuilt
from the lists above.
