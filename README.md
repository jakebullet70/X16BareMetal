# X16BareMetal

> **This project is parked since 2026-12-30.** New work goes to
> [X16MetalCircle](https://github.com/shaeon/X16MetalCircle) by Fernando Mosquera and Shaeon (Carlos Palmero). It is a
> bare metal Commander X16 emulator for the Raspberry Pi 3, 4 and 5, made from the same x16emu and Circle.
>
> 6502DOS starts on it. Copy `6502DOS.ROM` to the card as `x16/rom.bin`, copy `6502DOS.IMG` to the folder `x16`, and
> choose the image with F12, Disks.
>
> 0.1.0 Beta 3 of X16BareMetal stays on the [releases page](https://github.com/jakebullet70/X16BareMetal/releases).

A Commander X16 emulator for the Raspberry Pi with no operating system under it. The Pi powers on
straight into the X16.

The emulator is [x16emu](https://github.com/X16Community/x16-emulator) from the X16 Community. It runs on
[Circle](https://github.com/rsta2/circle), a bare metal library for the Raspberry Pi. The model is
[BMC64](https://github.com/randyrossi/bmc64), which does the same for the Commodore 64.

The standard system is [6502DOS](https://github.com/jakebullet70/6502DOS), a replacement ROM operating system for
the X16. It comes with the emulator and starts at power on. The stock X16 ROM works too.

This is an independent project. It is not an official Commander X16 or X16 Community project.

## Status

The last beta, 0.1.0 Beta 3, is for the Raspberry Pi 4. "Install" says how to put it on a card.

| Board | State |
|---|---|
| Raspberry Pi 4 | Works. The X16 runs at its full 8 MHz. |
| Raspberry Pi 3B | The kernel builds. It is not yet tested on a real board. |

What works on the Pi 4:

- [6502DOS](https://github.com/jakebullet70/6502DOS), the stock X16 ROM and the
  [Veranda](https://github.com/veranda-x16/veranda) desktop
- VERA graphics over HDMI
- PSG, PCM and YM2151 sound, over HDMI or the headphone jack
- USB keyboard and mouse
- The X16's SD card, as an image file on the Pi's card
- The X16's NVRAM and clock, kept on the Pi's card. The Pi has no clock battery, so the clock stops while the
  Pi is off. With the network on, the Pi sets the clock from a time server.
- A boot menu that picks the ROM
- Your own files on the X16's card, from a folder on the Pi's card
- New files for the Pi's card over Wi-Fi
- A network card for X16 programs, over the Pi's Wi-Fi

The USB joystick of THEC64 Mini works: up, down, left, right and two buttons. Other joysticks and gamepads are not
yet tested on a real Pi.

These parts of x16emu are left out: cartridges, the debugger, GIF and WAV recording, the host file system,
MIDI and the serial port.

## Install

New here? [Getting Started](docs/MANUAL.md) goes step by step from an empty SD card to files, a joystick and the network.
The [6502DOS User's Guide](https://github.com/jakebullet70/6502DOS/blob/main/docs/GUIDE.md) is about the DOS,
its BASIC and its database.

You need a Raspberry Pi 4, an SD card, a USB keyboard and an HDMI screen that takes 1920 x 1080 at 60 Hz.

1. Download `X16BareMetal-0.1.0-beta3-pi4.zip` from the
   [releases page](https://github.com/jakebullet70/X16BareMetal/releases).
2. Format the SD card as FAT32. **This erases everything on the card.** The
   [Raspberry Pi Imager](https://www.raspberrypi.com/software/) does this for a card of any size: pick "Erase" as
   the operating system. Windows does it for a card of up to 32 GB.
3. Unzip all the files to the card. They go in the root of the card, not in a folder.
4. Put the card in the Pi. Use the HDMI port next to the power plug.
5. Turn on the power. 6502DOS starts.

When the screen stays black or the picture is squeezed, change the screen mode in `config.txt`. `INSTALL.TXT` in
the zip gives the lines to change.

### Add the stock X16 ROM

The stock ROM is not in the zip.

1. Download x16emu from its [releases page](https://github.com/X16Community/x16-emulator/releases).
2. Copy its file `rom.bin` to the root of the card.
3. Rename it to `X16.ROM`.

At power on, a menu then asks which ROM to boot. Both ROMs use the same X16 SD card, `6502DOS.IMG`, which holds the
files of 6502DOS. `card.X16.ROM=` in "Settings" gives the stock ROM a card of its own.

### Update

Copy only `kernel8-rpi4.img` and `6502DOS.ROM` from the new zip to the card. A new `6502DOS.IMG` would replace the X16's
card and every file you saved on it. A new `x16bm.txt` would replace your settings.

Your `6502DOS.IMG` then still has the programs and the help of the 6502DOS before. To bring them up to date, use
[sd-tools](sd-tools) on a PC:

1. Put the Pi's card in the PC and start `SDTOOLS.EXE`.
2. Pick "6502DOS" and "An image that is there". Then pick `6502DOS.IMG` on the card.
3. Tick "The files of 6502DOS" and click "Make the image".

Your own files and settings stay. The image before it is kept as `6502DOS.IMG.bak`.

From 0.1.0 Beta 2, add the lines `timezone=` and `summertime=` to your `x16bm.txt` when you use the network. "Settings"
explains them.

From 0.1.0 Beta 1, copy every file of the zip, and then put your settings back into `x16bm.txt`. The X16's card is now
`6502DOS.IMG`. 7-Zip opens the old one, `SD.IMG`, on a PC, to get files that you saved.

## Keys

| Key | What it does |
|---|---|
| 1 to 9, in the boot menu | Boots that ROM |
| Enter, in the boot menu | Boots the ROM that `rom=` names. So does no key for 10 seconds. |
| R, at power on | Receives files over the network |
| Shift+Ctrl+R | Resets the X16 |
| Shift+Ctrl+Escape | Restarts the Pi |

The boot menu shows when the card has two or more `.ROM` files. With one, the Pi waits 3 seconds for R and then boots
that ROM. Enter boots it at once.

## The SD card

The Pi's card is FAT32. These files go in its root:

| File | What it is |
|---|---|
| `kernel8-rpi4.img` | The emulator for the Pi 4. On the Pi 3B it is `kernel8.img`. |
| `config.txt` | The Pi's own settings, with the screen mode |
| `x16bm.txt` | The emulator's settings |
| `6502DOS.ROM` | The ROM that boots by default |
| `X16.ROM` | The stock X16 ROM. This project does not include it. |
| `6502DOS.IMG` | The X16's SD card |
| The folder `6502DOS` | Your own files for `6502DOS.IMG`. You make this folder. The next section says how it works. |
| The Pi's boot files | They are in the zip. For a build of your own, see "Build". |

The emulator makes `NVRAM.BIN` and `CLOCK.TXT` itself.

## Your own files on the X16's card

The Pi moves files from a folder on its own card to the X16's SD card when it starts. The PC needs no program for it.

1. Make a folder `6502DOS` in the root of the Pi's card.
2. Copy your files into it. `6502DOS/GAMES/MY.PRG` becomes `/GAMES/MY.PRG` on the X16's card.
3. Start the Pi. Leave it on until the screen says how many files it copied, such as
   `6502DOS.IMG: 3 files copied, 59 MB free`. The boot menu comes after that.

The folder has the name of the image without `.IMG`. `6502DOS` goes into `6502DOS.IMG`, and `X16` into `X16.IMG`.

The Pi reads each file back from the image and then deletes it from the folder. A file replaces the one with the same
name in the image. A file that the Pi cannot copy stays in the folder, and the screen says why.

To get files out of an image, open it with 7-Zip on a PC.

[sd-tools](sd-tools) is a PC program that makes new images. It adds Veranda, a file manager, a BASIC compiler, test programs
and the X16's standard card when you tick them. Its zip is on the [releases page](https://github.com/jakebullet70/X16BareMetal/releases),
with `SDTOOLS.EXE` for Windows.

For the folder, the image needs 64 MB or more, as the one in the zip has. sd-tools makes a smaller one bigger, with the same
files. It keeps the old one as `6502DOS.IMG.bak`:

```bat
python sd-tools\sdtools.py 6502DOS.IMG -from 6502DOS.IMG -size 64
```

## Settings

`x16bm.txt` is a text file with one `name=value` on each line. A line that starts with `#` is off.

| Setting | Values | Without it |
|---|---|---|
| `rom=` | The ROM file to boot | `6502DOS.ROM` |
| `card=` | The image file that is the X16's SD card | `6502DOS.IMG` |
| `card.X16.ROM=` | The image file for one ROM only, here `X16.ROM` | The one from `card=` |
| `sound=` | `hdmi` or `jack` | `hdmi` |
| `speed=` | The CPU's speed in MHz, 1 to 10 | `8` |
| `keyboard=` | A layout name from the X16's `KEYMAP`, such as `EN-GB` | `ABC/X16`, the US layout |
| `network=` | `on` or `off`. "The X16 on the network" says what it does. | `off` |
| `timezone=` | The hours that your winter time is ahead of universal time, such as `+2`, `-5` or `+5:30` | `+0` |
| `summertime=` | The hour of summer time: `eu`, `us` or `off` | `off` |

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

1. Press R at power on, in the boot menu or in the wait for R. The Pi shows its address.
2. On the PC, run `SEND` with that address and the files:

```bat
SEND 192.168.1.23 build\circle\kernel8-rpi4.img
```

The Pi checks each file, keeps the old one as `.bak`, and restarts after the last file. `SEND` does not send
`6502DOS.IMG`.

**Warning:** while the Pi waits for files, anyone on the same network can send it one. `wpa_supplicant.conf`
holds your Wi-Fi password as plain text.

## The X16 on the network

With `network=on`, the X16 has a TexElec Serial & ESP32 network card at `$9FE0`, and its programs can go online.

1. Set up the Pi's Wi-Fi, as in "Files over Wi-Fi".
2. Add the line `network=on` to `x16bm.txt`.
3. Start the Pi. It joins the network while the X16 runs. When a program cannot connect at first, wait a little and
   try again.

The Pi also asks the time server `pool.ntp.org` for the time, once after each start, and sets the X16's clock. Set
`timezone=` and `summertime=` in `x16bm.txt` for your time zone. The clock keeps its old time until the Pi has joined the
network. A program gets the time from the card with the modem command `ATI7`, as `NETTIME` in 6502DOS does.

In 6502DOS, `NETSTAT` tells whether the network is on, and the Pi's address.

These programs work with it on the Pi 4: Term, Gopher, Chat and FTP in Veranda, and the Gopher browser of
[x16net](https://github.com/retrodores/x16net). Veranda File Share, and the MP3 and chip-music stations of Veranda Radio,
need firmware that the card does not have.

The card makes plain TCP connections over IPv4. TLS, SSH, UDP and calls from outside are left out. A program that needs
TLS cannot connect, such as Veranda Maps, or Veranda Web with an `https` page.

The Pi's Ethernet port is not yet tested on a real Pi.

**Warning:** a password that you type in Term or FTP goes over the network as plain text.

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

`CARD` does not format the card. It never writes over a `6502DOS.IMG` or an `x16bm.txt` that is already there. When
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
| [x16-emulator, branch serial-network](https://github.com/oodler577/x16-emulator) | The retrodores contributors | The serial and network card, `core/netcard.c`, and its sockets on the PC | BSD 2-clause |
| [X16MetalCircle](https://github.com/shaeon/X16MetalCircle) | Fernando Mosquera and Shaeon (Carlos Palmero) | The fix for VIA timer 1, one line in `core/via.c` | GPL-3.0 |
| Fake6502 | Mike Chambers | The CPU, in `core/cpu/`, as changed by the x16-emulator authors | Public domain |
| [FatFs](https://elm-chan.org/fsw/ff/) | ChaN | The Pi's SD card, through Circle | BSD-style |
| [wpa_supplicant](https://w1.fi/wpa_supplicant/) | Jouni Malinen and contributors | Wi-Fi, through Circle | BSD |

The Commander X16 is the computer that David Murray, The 8-Bit Guy, started.

This project's own code and documentation are written with the help of Claude, an AI model from Anthropic.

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
