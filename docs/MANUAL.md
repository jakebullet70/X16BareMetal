# X16BareMetal: Getting Started

This book starts with an empty SD card and ends with 6502DOS, the Commander X16's own BASIC, or both on your screen,
with sound, a joystick, your own files and the network. (A beta of the Veranda GUI can also be added.) Do chapters 1 to
4 in order. After that, read the chapters you need.

| Chapter | |
|---|---|
| [1. What you need](#1-what-you-need) | The parts, and the two cards |
| [2. Make the card](#2-make-the-card) | From an empty SD card to a card that starts |
| [3. The first start](#3-the-first-start) | What you see, and how to turn it off |
| [4. The first ten minutes](#4-the-first-ten-minutes) | Files, a text, and a program |
| [5. Keys](#5-keys) | Reset, restart, and the boot menu |
| [6. Settings](#6-settings) | Sound, speed, keyboard, time |
| [7. Your own files](#7-your-own-files) | From the PC to the X16 and back |
| [8. sd-tools](#8-sd-tools) | A PC program that makes cards for the X16 |
| [9. The X16's own ROM](#9-the-x16s-own-rom) | BASIC as on a real X16, with games and demos |
| [10. Veranda](#10-veranda) | A desktop with windows and a mouse |
| [11. Joystick and mouse](#11-joystick-and-mouse) | What works, and how to test it |
| [12. Wi-Fi and the network](#12-wi-fi-and-the-network) | The X16 online, and the right time |
| [13. Send files over Wi-Fi](#13-send-files-over-wi-fi) | Without taking the card out |
| [14. Backup and update](#14-backup-and-update) | Keep your files safe |
| [15. When something is wrong](#15-when-something-is-wrong) | What you see, and what to do |
| [16. What is not there](#16-what-is-not-there) | The limits of this version |

## 1. What you need

- A Raspberry Pi 4. The zip does not start on other models.
- A power supply for the Pi 4.
- An SD card for the Pi, and a way to put it in a PC. **Everything on the card is erased.**
- An HDMI screen that takes 1920 x 1080 at 60 Hz, and a cable with a micro HDMI plug for the Pi 4.
- A USB keyboard. A USB mouse and a USB joystick are extras.
- A PC. The steps for the card work on Windows, a Mac or Linux.

**There are two cards.** This matters in every chapter.

| Card | What it is |
|---|---|
| The Pi's card | The real SD card that you put in the Pi. It holds the emulator and its settings. |
| The X16's card | A file on the Pi's card, `6502DOS.IMG`. The X16 sees it as its own SD card, `C:`. |

Your programs and texts on the X16 are inside `6502DOS.IMG`. The PC does not show them in the Pi's card. Chapter 7
says how to move files in and out.

**There are two systems** for the X16. The zip has 6502DOS, with a prompt like the one of MS-DOS. The X16's own ROM,
with its BASIC, is not in the zip. Chapter 9 adds it.

## 2. Make the card

1. Get the newest zip for the Pi 4 from the [releases page](https://github.com/jakebullet70/X16BareMetal/releases).
   Its name is `X16BareMetal-`, the version, and `-pi4.zip`.
2. Format the SD card as FAT32. The [Raspberry Pi Imager](https://www.raspberrypi.com/software/) does this for a card
   of any size: pick your card, and pick "Erase" as the operating system. Windows does it for a card of up to 32 GB.
3. Unzip all the files to the card. They go in the root of the card, not in a folder.
4. Look at the card. `config.txt`, `kernel8-rpi4.img`, `x16bm.txt`, `6502DOS.ROM` and `6502DOS.IMG` are at the top,
   next to other files and the folder `licenses`.
5. Eject the card on the PC, and then take it out.

## 3. The first start

1. Put the card in the Pi.
2. Plug the screen into the HDMI port next to the power plug. Plug in the keyboard.
3. Turn on the screen and the Pi.

The screen lists what the Pi starts. The last line counts down 3 seconds:

```
Press R to receive files from the PC. Booting 6502DOS.ROM in 3 s.
```

Wait, or press Enter. 6502DOS tests its memory, checks its card, and shows its version and its prompt:

```
Ready...

6502DOS V0.1.7 Beta 7

C:\>
```

The X16 is ready. When the screen stays black, go to [chapter 15](#15-when-something-is-wrong).

### Turn it off

Do this each time, before you cut the power. The X16's card is closed and the clock is saved.

1. Type `SHUTDOWN`. It counts down 30 seconds, and any key stops it. `SHUTDOWN -NOW` does not count.
2. Wait for this line above the picture:

```
Safe to turn off the Pi. Shift+Ctrl+Escape restarts it.
```

3. Turn off the power.

## 4. The first ten minutes

Type a line and press Enter. Capital and small letters are the same. The Tab key completes the name of a file.

### Look around

```
DIR
CD \source\basic
DIR
CD \
LIST README.TXT
```

`DIR` lists the files. `CD` goes to a folder, and `CD \` goes back to the top. `LIST` shows a text.

`XT` is a file manager. It shows the folders at the left and the files at the right. Tab moves between them, and `Q`
ends it.

### Get help

```
HELP
HELP COPY
```

`HELP` lists the topics. `HELP COPY` tells about one of them.

### Make a folder and copy a file

```
MD MYFILES
COPY README.TXT MYFILES
REN MYFILES\README.TXT MYFILES\NOTES.TXT
DIR MYFILES
```

**Warning:** `REN` needs the folder in both names. Without it in the second name, the file moves out of the folder.

### Write a text

```
TED MYFILES\NOTES.TXT
```

Type as in any editor. Ctrl+S saves, Ctrl+Q ends, and F1 shows the keys.

### Write a program

```
BASIC
10 FOR I=1 TO 3
20 PRINT "Hello from the Pi";I
30 NEXT
RUN
SAVE "HELLO.BAS"
QUIT
```

`RUN` prints the line three times. `QUIT` goes back to 6502DOS. This starts the program again:

```
BASIC HELLO.BAS
```

After that you are in BASIC. `QUIT` leaves it.

For more, `HELPBAS` is the help of BASIC, and `HELPXBASE` is the help of the database `XBASE`. The
[6502DOS User's Guide](https://github.com/jakebullet70/6502DOS/blob/main/docs/GUIDE.md) shows all of
it step by step: the DOS, BASIC, XBASE and your own settings.

### Change the colors

```
REG THEME = LIGHT
CONCOLOR
CLS
```

The themes are `DARK`, `LIGHT` and `GRAY`. The X16 keeps your pick.

## 5. Keys

| Key | What it does |
|---|---|
| Shift+Ctrl+R | Resets the X16. The Pi stays on. |
| Shift+Ctrl+Escape | Restarts the Pi. |
| R, while the Pi counts down | Receives files from a PC. See chapter 13. |
| Enter, while the Pi counts down | Starts the X16 at once. |

With two or more `.ROM` files on the Pi's card, a menu shows in place of the 3 seconds:

```
Boot which ROM?

  1  6502DOS.ROM
  2  X16.ROM

  R  Receive files from the PC
```

Press the number of the ROM. Without a key, the Pi boots the ROM that `rom=` names in the settings, after 10 seconds.

## 6. Settings

The settings are in the text file `x16bm.txt` on the Pi's card.

1. Put the Pi's card in the PC.
2. Open `x16bm.txt` with a text editor, such as Notepad.
3. Change a value, and save the file.
4. Put the card back in the Pi, and turn it on.

Each line is `name=value`. A line that starts with `#` is off. Take the `#` away to turn it on. Keep one line for each
name.

| Line | What it does |
|---|---|
| `sound=hdmi` | The sound comes from the screen. `sound=jack` is for the Pi's headphone jack. |
| `speed=8` | The X16's speed in MHz, from 1 to 10. A real X16 runs at 8. |
| `keyboard=ABC/X16` | The keyboard's layout, here the US one. `keyboard=DE-DE` is German. The file lists all of them. 6502DOS has the US layout only. |
| `rom=6502DOS.ROM` | The ROM that starts when you press no key. |
| `card=6502DOS.IMG` | The file that is the X16's card. |
| `card.X16.ROM=X16.IMG` | A card for one ROM only, here for `X16.ROM`. |
| `network=on` | Turns the network on. See chapter 12. |
| `timezone=+0` | Your time zone. See chapter 12. |
| `summertime=off` | The hour of summer time. See chapter 12. |

### Set the clock

The Pi has no clock battery. The X16's clock stops while the Pi is off, and goes on from there at the next start. With
the network on, the Pi sets the clock by itself. Without it, type the date and the time in 6502DOS:

```
DATE 2026-12-30
TIME 18:30
```

## 7. Your own files

### From the PC to the X16

The Pi moves files from a folder on its own card to the X16's card when it starts.

1. Put the Pi's card in the PC.
2. Make a folder `6502DOS` in the root of the card. It has the name of the image, without `.IMG`.
3. Copy your files into that folder. `6502DOS\GAMES\MY.PRG` becomes `C:\GAMES\MY.PRG` on the X16.
4. Put the card back in the Pi, and turn it on. Leave it on until the screen says how many files it copied:

```
6502DOS.IMG: 3 files copied, 59 MB free
```

The files move, so the folder is empty after that. Keep your own copy on the PC. A file replaces the one with the same
name on the X16's card. A file that the Pi cannot copy stays in the folder, and the screen says why.

A `.PRG` program that is made for the X16's own ROM can need that ROM. Start it as chapter 9 says.

### From the X16 to the PC

1. Turn the Pi off as in chapter 3, and put its card in the PC.
2. Open `6502DOS.IMG` with [7-Zip](https://www.7-zip.org).
3. Drag your files out.

## 8. sd-tools

sd-tools is a program for the PC. It makes new cards for the X16, and puts more on the card that you have. You need it
for chapters 9 to 11, and for updates.

1. Get the zip whose name starts with `sd-tools-` from the
   [releases page](https://github.com/jakebullet70/X16BareMetal/releases).
2. Unzip the whole folder.
3. On Windows, start `SDTOOLS.EXE`. Windows can say that it protected your PC, because the program is not signed.
   Click "More info", then "Run anyway".

On a Mac or Linux it needs Python. `SDTOOLS.TXT` in the zip says how.

The window goes from top to bottom:

| Part | What you pick |
|---|---|
| For | The system: "The X16's own ROM" or "6502DOS" |
| Start from | "A new image", or "An image that is there" to add to one |
| Put on it | The programs for the card |
| My own files | A folder on the PC with your files. Leave it empty for none. |
| Size | "Automatic" leaves a quarter of the image free. |
| Save as | The name of the image |

Click "Make the image". The list at the bottom shows what it does and downloads. An image with the same name is kept,
with `.bak` after its name.

## 9. The X16's own ROM

The X16's own ROM has BASIC, as on a real X16. You need two things: the ROM, and a card for it.

### The ROM

1. Download x16emu from its [releases page](https://github.com/X16Community/x16-emulator/releases), and unzip it.
2. Copy its file `rom.bin` to the root of the Pi's card.
3. Rename it to `X16.ROM`.

### A card with games and demos

1. Start sd-tools. Pick "The X16's own ROM" and "A new image".
2. Tick "The X16's standard card", and what else you like. The standard card is a download of 126 MB, and sd-tools
   shows its license first.
3. Click "Make the image". This makes `X16.IMG`.
4. Copy `X16.IMG` to the root of the Pi's card.
5. Add this line to `x16bm.txt`:

```
card.X16.ROM=X16.IMG
```

6. Start the Pi, and press the number of `X16.ROM` in the menu.

Without the line in step 5, `X16.ROM` uses the card of 6502DOS.

### Start a program

```
DOS"$"
DOS"CD:/X16BM"
LOAD"KEYS.PRG"
RUN
```

`DOS"$"` lists the files. `DOS"CD:/X16BM"` goes to a folder. The folder `/X16BM` is there when you ticked "Test
programs".

### Turn it off

Type `POWEROFF`, and wait for "Safe to turn off the Pi".

To set the clock without the network, type the date and the time:

```
DA$="20261230"
TI$="183000"
```

## 10. Veranda

[Veranda](https://github.com/veranda-x16/veranda) is a desktop for the X16's own ROM. It is a beta, and sd-tools
downloads the latest release. You need `X16.ROM` from chapter 9 and a USB mouse.

1. Make `X16.IMG` as in chapter 9, and tick "Veranda" too. To add it to the `X16.IMG` that you have, pick "An image
   that is there".
2. Start the Pi, and pick `X16.ROM`.
3. Type:

```
DOS"CD:VERANDA"
BOOT
```

At its first start, Veranda puts its files in their folders. After that the desktop shows.

## 11. Joystick and mouse

Plug them into the Pi's USB ports. You can do this while the X16 runs. The X16 takes up to two joysticks or gamepads.

The USB joystick of THEC64 Mini works. Other joysticks and gamepads can work, and are not yet tested on a real Pi.

To test a joystick, the card needs the test programs. In sd-tools, tick "Test programs" and make the image. To add
them to the card that you have, pick "An image that is there" first.

| System | Type |
|---|---|
| 6502DOS | `X16BM\PADTEST` |
| The X16's own ROM | `DOS"CD:/X16BM"`, then `LOAD"GAMEPAD.PRG"`, then `RUN` |

A button turns green once it has worked. Esc ends the test.

## 12. Wi-Fi and the network

The network is off at first. With it on, the X16 has a network card, and the Pi sets the X16's clock.

### Set up the Wi-Fi

The Pi's Wi-Fi chip needs three files that are not in the zip.

1. Make a folder `firmware` in the root of the Pi's card.
2. Download these three files into it, and give them the names in the table. In the browser, right-click a link and
   save it.

| Download | Name on the card |
|---|---|
| [cyfmac43455-sdio-minimal.bin](https://github.com/RPi-Distro/firmware-nonfree/raw/c9d3ae6584ab79d19a4f94ccf701e888f9f87a53/debian/config/brcm80211/cypress/cyfmac43455-sdio-minimal.bin) | `brcmfmac43455-sdio.bin` |
| [brcmfmac43455-sdio.txt](https://github.com/RPi-Distro/firmware-nonfree/raw/c9d3ae6584ab79d19a4f94ccf701e888f9f87a53/debian/config/brcm80211/brcm/brcmfmac43455-sdio.txt) | `brcmfmac43455-sdio.txt` |
| [cyfmac43455-sdio.clm_blob](https://github.com/RPi-Distro/firmware-nonfree/raw/c9d3ae6584ab79d19a4f94ccf701e888f9f87a53/debian/config/brcm80211/cypress/cyfmac43455-sdio.clm_blob) | `brcmfmac43455-sdio.clm_blob` |

3. Make a text file `wpa_supplicant.conf` in the root of the card, with the text below. Put in your country's two
   capital letters, the name of your Wi-Fi, and its password. The Wi-Fi has to take WPA2.

```ini
country=DE

network={
	ssid="my-ssid"
	psk="my-password"
	proto=WPA2
	key_mgmt=WPA-PSK
}
```

**Warning:** this file holds your Wi-Fi password as plain text. Anyone with the card can read it.

### Turn the network on

1. In `x16bm.txt`, take the `#` away in front of `network=on`.
2. Set `timezone=` to the hours that your winter time is ahead of universal time, such as `+2`, `-5` or `+5:30`.
3. Set `summertime=` to `eu`, `us` or `off`.
4. Start the Pi. It joins the Wi-Fi while the X16 runs.

In 6502DOS, wait a few seconds and type:

```
NETSTAT
NETTIME
```

`NETSTAT` shows whether the network is on, and the Pi's address. `NETTIME` sets the clock and shows the time. The Pi
also sets the clock by itself, once after each start.

### Go online

These programs work: Term, Gopher, Chat and FTP in Veranda, in the folder `/VERANDA/APPS/Internet`, and the Gopher
browser of [x16net](https://github.com/retrodores/x16net).

The network card makes plain connections only. A page with `https` does not work.

**Warning:** a password that you type in Term or FTP goes over the network as plain text.

## 13. Send files over Wi-Fi

The Pi can take a file for the root of its own card over the network, such as a new `x16bm.txt`. The Wi-Fi has to be
set up as in chapter 12. The line `network=on` is not needed for this.

On the PC you need [Python 3](https://www.python.org) and the file
[send.py](https://github.com/jakebullet70/X16BareMetal/blob/main/tools/send.py) of this project. GitHub has a button
for it, "Download raw file".

1. Start the Pi, and press R while it counts down or in the boot menu.
2. Wait until the Pi shows its address, as in `Ready. On the PC:  SEND 192.168.1.23 FILE`.
3. On the PC, open a command window in the folder with `send.py`. Type this, with the address that the Pi shows. On a
   Mac or Linux, type `python3`.

```
python send.py 192.168.1.23 x16bm.txt
```

The Pi checks each file, keeps the old one with `.bak` after its name, and restarts. Escape on the Pi restarts it
without a file.

`send.py` does not send `6502DOS.IMG`, because that file holds everything you saved on the X16.

**Warning:** while the Pi waits, anyone on the same network can send it a file.

## 14. Backup and update

### Backup

Everything you save on the X16 is in one file. Turn the Pi off as in chapter 3, put its card in the PC, and copy
`6502DOS.IMG` to the PC. With a card of its own for `X16.ROM`, copy `X16.IMG` too. Your settings are in `x16bm.txt`.

### Update

Make a backup first.

1. Turn the Pi off as in chapter 3, and put its card in the PC.
2. Copy only `kernel8-rpi4.img` and `6502DOS.ROM` from the new zip to the Pi's card.
3. Start `SDTOOLS.EXE` of the new sd-tools.
4. Pick "6502DOS" and "An image that is there". Then pick `6502DOS.IMG` on the Pi's card.
5. Tick "The files of 6502DOS", and click "Make the image".

Your own files and settings stay.

**Warning:** do not copy `6502DOS.IMG` from the new zip. It replaces the X16's card and every file you saved on it. A
new `x16bm.txt` replaces your settings.

`INSTALL.TXT` in the new zip says when a version needs more steps.

## 15. When something is wrong

| What you see | What to do |
|---|---|
| The screen stays black | Check that the cable is in the HDMI port next to the power plug. Then open `config.txt` on the Pi's card and change `hdmi_mode=16` to `hdmi_mode=4`. That is 1280 x 720. |
| The picture is squeezed from the sides | In `config.txt`, change `hdmi_group=1` to `hdmi_group=2`, and `hdmi_mode=16` to `hdmi_mode=35`. That is 1280 x 1024. |
| No sound | Look at `sound=` in `x16bm.txt`: `hdmi` for the screen, `jack` for the headphone jack. |
| The sound breaks up | Set `speed=8` in `x16bm.txt`. The Pi cannot always keep up with more. |
| The menu does not show `X16.ROM` | Windows can hide the end of a name, so the file is really `X16.ROM.bin`. In the Explorer, turn on "File name extensions" and rename it. |
| A change in `x16bm.txt` does nothing | Check that the line has no `#` in front, and that no other line has the same name. |
| Files stay in the folder `6502DOS` | The screen says why at the start, such as `the image has no room for it`. |
| "it is too small for that, an image needs 64 MB" | Open the image in sd-tools with "An image that is there", pick the size "64 MB", and make it again. |
| "The Wi-Fi settings have no country code" | Write your country's two capital letters in `wpa_supplicant.conf`, as in `country=GB`. |
| "The Pi's Wi-Fi chip does not know the country code" | Use the code of a country nearby. |
| "Cannot start the Wi-Fi with the files in" | Check the names of the three files in the folder `firmware`. |
| The Pi never gets an address | Check the name and the password in `wpa_supplicant.conf`, and that the file is not really `wpa_supplicant.conf.txt`. |
| `NETSTAT` says "No network: no network card" | Set `network=on` in `x16bm.txt`, and restart the Pi. |
| The clock is wrong by whole hours | Set `timezone=` and `summertime=` in `x16bm.txt`. |

To check the X16's card for errors, type `CHKDSK` in 6502DOS. It only reads, and changes nothing.

Report a problem at https://github.com/jakebullet70/X16BareMetal/issues. Say which version you have, and what the
screen shows.

## 16. What is not there

- The zip is for the Raspberry Pi 4 only.
- Cartridges, MIDI and the serial port are left out.
- The network over the Pi's Ethernet port is not yet tested on a real Pi.
- The network card has no TLS, SSH or UDP, and takes no calls from outside.

The [README](../README.md) has the full list of files and settings, and says how to build the project yourself.