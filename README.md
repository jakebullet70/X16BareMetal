# X16BareMetal

A Commander X16 emulator for the Raspberry Pi with no operating system under it. The Pi powers on
straight into the X16.

The emulator is [x16emu](https://github.com/X16Community/x16-emulator) from the X16 Community. It runs on
[Circle](https://github.com/rsta2/circle), a bare metal library for the Raspberry Pi. The model is
[BMC64](https://github.com/randyrossi/bmc64), which does the same for the Commodore 64.

This is an independent project. It is not an official Commander X16 or X16 Community project.

## Status

There is no release yet. To try it, build it from source.

| Board | State |
|---|---|
| Raspberry Pi 4 | Works. The X16 runs at its full 8 MHz. |
| Raspberry Pi 3B | The kernel builds. It is not yet tested on a real board. |

What works on the Pi 4:

- The stock X16 ROM, 6502DOS and the [Veranda](https://github.com/veranda-x16/veranda) desktop
- VERA graphics over HDMI
- PSG, PCM and YM2151 sound, over HDMI or the headphone jack
- USB keyboard and mouse
- The X16's SD card, as an image file on the Pi's card
- The X16's NVRAM and clock, kept on the Pi's card. The Pi has no clock battery, so the clock stops while the
  Pi is off.
- A boot menu that picks the ROM
- New files for the Pi's card over Wi-Fi

USB gamepads are in the kernel and not yet tested on a real Pi.

These parts of x16emu are left out: cartridges, the debugger, GIF and WAV recording, the host file system,
MIDI and the serial port.

## Keys

| Key | What it does |
|---|---|
| 1 to 9, in the boot menu | Boots that ROM |
| Enter, in the boot menu | Boots the ROM that `rom=` names. So does no key for 10 seconds. |
| R, in the boot menu | Receives files over the network |
| Shift+Ctrl+R | Resets the X16 |
| Shift+Ctrl+Escape | Restarts the Pi |

The boot menu shows when the card has two or more `.ROM` files.

## The SD card

The Pi's card is FAT32. These files go in its root:

| File | What it is |
|---|---|
| `kernel8-rpi4.img` | The emulator for the Pi 4. On the Pi 3B it is `kernel8.img`. |
| `config.txt` | The Pi's own settings, with the screen mode |
| `x16bm.txt` | The emulator's settings |
| `6502DOS.ROM` | The ROM that boots by default |
| `X16.ROM` | The stock X16 ROM. This project does not include it. |
| `SD.IMG` | The X16's SD card |
| The Pi's boot files | See "Build" |

The emulator makes `NVRAM.BIN` and `CLOCK.TXT` itself.

## Settings

`x16bm.txt` is a text file with one `name=value` on each line. A line that starts with `#` is off.

| Setting | Values | Without it |
|---|---|---|
| `rom=` | The ROM file to boot | `6502DOS.ROM` |
| `card=` | The image file that is the X16's SD card | `SD.IMG` |
| `card.X16.ROM=` | The image file for one ROM only, here `X16.ROM` | The one from `card=` |
| `sound=` | `hdmi` or `jack` | `hdmi` |
| `speed=` | The CPU's speed in MHz, 1 to 10 | `8` |
| `keyboard=` | A layout name from the X16's `KEYMAP`, such as `EN-GB` | `ABC/X16`, the US layout |

[host/circle/x16bm.txt](host/circle/x16bm.txt) lists every keyboard layout.

## Files over Wi-Fi

The Pi can take a new kernel, ROM or settings file over the network. Without Wi-Fi settings on the card it uses
the Ethernet port. For the Pi 4's own Wi-Fi, the card needs:

- In the folder `firmware`: `brcmfmac43455-sdio.bin`, `brcmfmac43455-sdio.txt` and
  `brcmfmac43455-sdio.clm_blob`, from [RPi-Distro/firmware-nonfree](https://github.com/RPi-Distro/firmware-nonfree)
- In the root: `wpa_supplicant.conf`, with your country's two capital letters and your WPA2 network:

```ini
country=DE

network={
	ssid="my-ssid"
	psk="my-password"
	proto=WPA2
	key_mgmt=WPA-PSK
}
```

To send files:

1. Press R in the boot menu. The Pi shows its address.
2. On the PC, run `SEND` with that address and the files:

```bat
SEND 192.168.1.23 build\circle\kernel8-rpi4.img
```

The Pi checks each file, keeps the old one as `.bak`, and restarts after the last file. `SEND` does not send
`SD.IMG`.

**Warning:** while the Pi waits for files, anyone on the same network can send it one. `wpa_supplicant.conf`
holds your Wi-Fi password as plain text.

## Build

The build runs on Windows and needs:

- [MSYS2](https://www.msys2.org), with its MINGW64 shell and `make`
- The [Arm GNU toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) 15.2.Rel1 for
  `aarch64-none-elf`, with its `bin` first on PATH
- Git and Python 3

**1. Get the libraries.** Run these in Git Bash, in this project's folder. The sources need LF line ends.

```sh
git clone -c core.autocrlf=false --branch v21 https://github.com/smuehlst/circle-stdlib upstream/circle-stdlib
cd upstream/circle-stdlib
git -c core.autocrlf=false submodule update --init libs/circle libs/circle-newlib
git -C libs/circle -c core.autocrlf=false submodule update --init addon/wlan/hostap
```

**2. Build the libraries and the kernel.** Run these in the MINGW64 shell, in this project's folder.

```sh
cd upstream/circle-stdlib
bash ../../tools/csconf.sh -r 4 -p aarch64-none-elf- -o ARM_ALLOW_MULTI_CORE -o DEPTH=32
make -j16 MAKEINFO=true
make -C libs/circle/boot/armstub armstub8-rpi4.bin
cd ../../host/circle
make -j16
```

The kernel is `build/circle/kernel8-rpi4.img`.

**3. Get the Pi's boot files.** They are in the folder `boot` of
[raspberrypi/firmware](https://github.com/raspberrypi/firmware), at commit
`0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68`. Put them in `build/firmware`:

- Pi 4: `start4.elf`, `fixup4.dat`, `bcm2711-rpi-4-b.dtb`, `LICENCE.broadcom`
- Pi 3B: `bootcode.bin`, `start.elf`, `fixup.dat`, `LICENCE.broadcom`

**4. Make the card.** To have the stock ROM too, first copy `rom.bin` from an x16emu release to
`build/rom/X16.ROM`. Then, for a FAT32 card in drive `M:`:

```bat
CARD M:
```

`CARD` does not format the card. It never writes over an `SD.IMG` or an `x16bm.txt` that is already there. When
Python is somewhere else than its default folder, set `PYTHON` to its path first.

**For the Pi 3B**, clone the libraries into `upstream/circle-stdlib-pi3` and use `-r 3` in place of `-r 4`. The
boot stub is not needed. Build the kernel with `make -j16 PI3=1` and make the card with `CARD M: -pi3`.

## Credits

X16BareMetal stands on the work of others. Thank you to all of them.

| Project | By | Used for | License |
|---|---|---|---|
| [x16-emulator](https://github.com/X16Community/x16-emulator) | Michael Steil, Frank van den Hoef, Stephen Horn, MooingLemur and the X16 Community | The emulator itself, in `core/` | BSD 2-clause |
| [Circle](https://github.com/rsta2/circle) | Rene Stange and contributors | Boot, USB, video, sound, SD card, network and CPU cores on the Pi | GPL-3.0 |
| [circle-stdlib](https://github.com/smuehlst/circle-stdlib) | Stephan Muehlstrasser and contributors | The C and C++ libraries for Circle, with newlib | GPL-3.0 |
| [BMC64](https://github.com/randyrossi/bmc64) | Randy Rossi | The model for this project | GPL-3.0 |
| [ymfm](https://github.com/aaronsgiles/ymfm) | Aaron Giles | The YM2151, in `core/extern/ymfm/` | BSD 3-clause |
| Fake6502 | Mike Chambers | The CPU, in `core/cpu/`, as changed by the x16-emulator authors | Public domain |
| [FatFs](https://elm-chan.org/fsw/ff/) | ChaN | The Pi's SD card, through Circle | BSD-style |
| [wpa_supplicant](https://w1.fi/wpa_supplicant/) | Jouni Malinen and contributors | Wi-Fi, through Circle | BSD |

The Commander X16 is the computer that David Murray, The 8-Bit Guy, started.

## License

X16BareMetal is under the GNU General Public License, version 3, the license of BMC64, Circle and
circle-stdlib. The full text is in [LICENSE](LICENSE). It comes with no warranty.

Some parts keep their own license:

- `core/` is from x16-emulator, under the BSD 2-clause license in [core/LICENSE](core/LICENSE). The changes made
  for this project carry the mark `X16BM`.
- `core/extern/ymfm/` is under the BSD 3-clause license in
  [core/extern/ymfm/LICENSE](core/extern/ymfm/LICENSE).
- `payload/` holds 6502DOS, a separate program, under the MIT license in [payload/LICENSE](payload/LICENSE).
  [payload/NOTICE](payload/NOTICE) lists the code in it from others.

The stock X16 ROM and the Raspberry Pi's boot files are not in this repository. They have their own licenses.
