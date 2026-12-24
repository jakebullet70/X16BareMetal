# sd-tools

A plan for beta 2. Nothing here is built.

`sd-tools` is a PC program that makes SD card images for the X16. The user picks what goes on the card. The image works in
the PC's x16emu and in X16BareMetal on the Pi. It is a download of its own, beside the zip for the Pi.

## What the user sees

One window:

| Field | Choices |
|---|---|
| Start from | A new image, or an image that is there |
| For | The X16's own ROM, or 6502DOS |
| Put on it, for the X16's ROM | The X16's standard card, Veranda, XFMGR2, the GPC compiler, our test programs |
| Put on it, for 6502DOS | The files of 6502DOS |
| My own files | A folder on the PC, for either |
| Size | 64 MB, 256 MB, 512 MB, 1 GB or 2 GB |
| Label | Up to 11 characters |
| Save as | The name of the image |

- With an image that is there, its files stay and the new ones are added. The size can grow.
- Folders with the same name become one folder. Upper and lower case count as the same.
- The user's own file replaces a file of the same name, and the window names each one it replaced.
- The window offers the smallest size that keeps a quarter of the image free. A size that is too small cannot be picked.
- The new image is read back and compared with every file before it gets its name. An old image under that name stays with
  `.bak` after its name.

The same choices are switches, for tests and for Mac and Linux. Without an image name the window opens.

```
sdtools.py IMAGE [-from IMAGE] [-card] [-veranda] [-xfmgr] [-gpc] [-tests] [-6502dos]
           [-files FOLDER] [-size MB] [-label TEXT]
```

| Switch | Puts on the image |
|---|---|
| `-from IMAGE` | The files of an image that is there |
| `-card` | The X16's standard card. It prints the license and asks for a yes. |
| `-veranda`, `-xfmgr`, `-gpc` | Veranda, XFMGR2, GPC |
| `-tests` | Our test programs, in `/X16BM` |
| `-6502dos` | The files of 6502DOS. It does not go with the five above. |
| `-files FOLDER` | The files of a folder on the PC |

An example, a card with the X16's files, the file manager and the compiler:

```
sdtools.py X16.IMG -card -xfmgr -gpc -size 512
```

## Where the files come from

| Files | Source | License |
|---|---|---|
| The X16's standard card | Download, 126 MB, `github.com/cx16forum/sdcard` | Its own. Not in our zip. |
| Veranda | Download, 2.5 MB, its newest release | MIT |
| XFMGR2 | Download, 70 KB, its newest release. Build 197 or later. | MIT |
| GPC, the BASIC compiler | Download, 1.6 MB, the newest release of `github.com/jakebullet70/x16-blitz-compiler` | MIT. Its BASLOAD-GPC has its own license, in the zip. |
| 6502DOS | In our zip, as `SD.IMG`. It has no release on GitHub. | Its `LICENSE` and `NOTICE` go in the zip |
| Our test programs | In our zip, as `.PRG` files | GPL-3.0 |

The standard card's license names three places to use it: an X16, the official emulator and authorized clones. A Pi with
X16BareMetal is not in that list. The window shows the license before the download, and the user says yes or no.

GPC's zip holds one folder, `GPC`. It goes in the top folder of the image, where GPC looks for its files. GPC 1.2.0 is
for the X16's ROM R49. XFMGR2 goes in as its installer does it: the folder `/XFMGR` and the launcher `/XT`.

A download stays in a folder beside the program, for the next image.

## Sizes

The cluster size is the largest that gives the image 65,526 clusters or more. Other systems take an image with fewer for
FAT16, and FatFs, which the drop folder of `docs/DROP.md` uses, does not mount it.

| Image | Bytes in a cluster | Holds |
|---|---|---|
| 64 MB | 512 | 6502DOS, or Veranda, XFMGR2 and GPC |
| 256 MB | 2,048 | The standard card with about 9 MB free, too little for Veranda and GPC |
| 512 MB | 4,096 | The standard card and everything else |
| 1 GB | 8,192 | The same, with more room |
| 2 GB | 16,384 | The same, with more room |

The standard card has 4,590 files, 250,260,873 bytes.

## How it works

It is Python with no added packages, in the folder `sd-tools/`:

| File | Holds |
|---|---|
| `image.py` | Reads an image, makes an image and compares the two |
| `sources.py` | The downloads, and where their files go on the card |
| `sdtools.py` | The switches and the window |
| `tests.py` | The tests on the PC |

- The window is `tkinter`, which comes with Python.
- `BUILDGUI.EXE` of 6502DOS is made with PyInstaller, and so is `SDTOOLS.EXE`. Windows users then need no Python.
- `image.py` starts as a copy of `tools/mksd.py`. `sources.py` takes the downloads of `tools/mkx16card.py`.

## Tests on the PC

`tests.py` starts x16emu R49 with an image, types commands and reads what the X16 prints. The tests of 6502DOS,
`C:\dev\6502DOS\tools\tests.py`, work the same way:

```
x16emu.exe -rom X16.ROM -sdcard COPY.IMG -bas KEYS.TXT -echo raw -warp -sound none
```

x16emu writes to the image it opens. Each test runs on a copy. A test stops its own x16emu, by PID.

| Test | Passes when |
|---|---|
| In and out | `SD.IMG`, `X16.IMG` and `VERANDA.IMG` go through `image.py` with every file, date, label and mark the same |
| Sizes | At all five sizes, 7-Zip finds no error, and the X16's ROM reads the first and the last file of the image |
| 6502DOS | It starts from an image of each size, and its `CHKDSK` finds no error |
| Own files | A file of the user's folder prints the same on the X16, with a long name and in a folder |
| XFMGR2 | `LOAD"/XT"` and `RUN` show its two panes |
| GPC | It compiles a small program on the image, and the compiled program prints its line |
| Veranda | `DOS"CD:VERANDA"` and `BOOT` show its desktop |
| Test programs | One of `/X16BM` starts |
| After writing | The image of the GPC test still has every other file the same |

GPC reads its job from the file `GPC.INPUT`, so its test types nothing into its screens. The tests of XFMGR2 and Veranda
save a picture of the screen, and someone looks at it.

## Traps

- Windows cannot store some names that an image can hold, such as `CON`. The files of an image never go through a folder on
  the PC.
- `mksd.py` leaves out names that start with a dot. In an image that is there, they stay.
- `mksd.read` does not give the label or a file's read-only and hidden marks. The copy has to carry them over.
- `mksd.read` does not know the marks for lower case in an 8.3 name. FatFs and Windows write them.
- `mksd.read` loads the whole image into memory. With 2 GB that is too much.
- Windows can warn about an `.exe` that is not signed.

## Steps

| # | Step | Checked by |
|---|---|---|
| 1 | `image.py`: read an image, add files, make it in each size. | The PC: in and out, sizes, 6502DOS |
| 2 | `sources.py` and the switches, for the X16's ROM. | The PC: XFMGR2, GPC, Veranda, test programs, own files, after writing |
| 3 | `-6502dos`, with the user's own files. | The PC: 6502DOS, own files |
| 4 | The window. | The user, on the PC |
| 5 | `SDTOOLS.EXE` and its zip. | The PC: a folder without the project, then the images in x16emu |
| 6 | The texts: a page for the tool, and Veranda's steps in `INSTALL.TXT` without Python. | The user |
| 7 | One image for the X16's ROM and one for 6502DOS on the Pi. | The Pi 4 |

Steps 1 to 6 need no Pi.

## Open

- 6502DOS is not yet run on an image over 4 MB or with clusters over 512 bytes. Step 1 tests it on the PC. If a size fails,
  the window does not offer it for 6502DOS.
- The largest image that is run so far has 337 MB. Step 1 tests 1 GB and 2 GB on the PC, and step 7 one image on the Pi.
- An image written to a real SD card for a real X16 is not tested.
- `SDTOOLS.EXE` is for Windows. On Mac and Linux the script needs Python 3.
