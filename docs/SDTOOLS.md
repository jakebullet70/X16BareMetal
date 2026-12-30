# sd-tools

A part of beta 2. All seven steps of the plan below are done.

`sd-tools` is a PC program that makes SD card images for the X16. The user picks what goes on the card. The image works in
the PC's x16emu and in X16BareMetal on the Pi. It is a download of its own, beside the zip for the Pi.

## What the user sees

One window:

| Field | Choices |
|---|---|
| For | The X16's own ROM, or 6502DOS |
| Start from | A new image, or an image that is there |
| Put on it, for the X16's ROM | The X16's standard card, Veranda, XFMGR2, the GPC compiler, our test programs |
| Put on it, for 6502DOS | The files of 6502DOS, our test programs |
| My own files | A folder on the PC, for either |
| Size | Automatic, 64 MB, 256 MB, 512 MB, 1 GB or 2 GB |
| Label | Up to 11 characters. Empty stands for `X16 CARD`, `6502DOS`, or the label that the image has. |
| Save as | The name of the image |

- With an image that is there, its files stay and the new ones are added. The size can grow.
- Folders with the same name become one folder. Upper and lower case count as the same.
- A new file replaces a file of the same name, and the window names the first 20 of each source.
- An image keeps its own `XFMGR.CFG`, `6502DOS.INI`, `6502DOS.REG`, `startup.cmd` and the files in `DOCUMENTS` when
  XFMGR2, 6502DOS or Veranda goes on it again. A file in the user's folder replaces them.
- Automatic is the smallest size that keeps a quarter of the image free, and never smaller than the image it starts from. A
  size that is too small gives an error that names the size that is enough.
- Stop ends the work. The image that was there stays as it was, also after an error.
- The new image is read back and compared with every file before it gets its name. An old image under that name stays with
  `.bak` after its name.

The same choices are switches, for the tests and for a command window. Without switches the window opens.

```
sdtools.py IMAGE [-from IMAGE] [-card] [-veranda] [-xfmgr] [-gpc] [-tests] [-6502dos]
           [-files FOLDER] [-size MB] [-label TEXT]
```

| Switch | Puts on the image |
|---|---|
| `-from IMAGE` | The files of an image that is there |
| `-card` | The X16's standard card. It prints the license and asks for a yes. |
| `-veranda`, `-xfmgr`, `-gpc` | Veranda, XFMGR2, GPC |
| `-tests` | Our test programs, in `/X16BM`. A card of 6502DOS gets the ones for 6502DOS. |
| `-6502dos` | The files of 6502DOS. Of the five above, only `-tests` goes with them. |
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
| 6502DOS | In our zip, as `6502DOS.IMG`. It has no release on GitHub. | Its `LICENSE` and `NOTICE` go in the zip |
| Our test programs | In our zip, as `.PRG` files for the X16's ROM and `.COM` files for 6502DOS | GPL-3.0 |

The standard card's license names three places to use it: an X16, the official emulator and authorized clones. A Pi with
X16BareMetal is not in that list. The window shows the license before the download, and the user says yes or no.

GPC's zip holds one folder, `GPC`. It goes in the top folder of the image, where GPC looks for its files. GPC 1.2.0 is
for the X16's ROM R49. XFMGR2 goes in as its installer does it: the folder `/XFMGR` and the launcher `/XT`.

The test programs are the ones of `samples/`: `.BAS` for the X16's ROM, and `.UXB`, which is UXCBASIC, for 6502DOS.
`mkfiles.py` compiles the `.UXB` ones with the compiler in the folder `6502DOS` beside this project. The network test is
`NETSTAT`, which is a part of 6502DOS. There is no network test for the X16's ROM.

A download stays in the folder `downloads` beside the program. It is used again while it is the newest one, and also when
GitHub cannot be reached. The license of the standard card is shown before each download of it.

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
| `cards.py` | `Job`, what the user picked, and `build()`, which makes the image from it |
| `sdtools.py` | The switches |
| `window.py` | The window, in `tkinter`, which comes with Python |
| `tests.py` | The tests on the PC |
| `mkfiles.py` | Makes the folder `files/`: `6502DOS.IMG` of 6502DOS, its license and notice, and the test programs |
| `mkzip.py` | Makes `SDTOOLS.EXE` with PyInstaller and `sdtools.spec`, and the zip in `build/release/` |
| `SDTOOLS.TXT` | The text for the user, in the zip |

`files/` and `downloads/` are not in Git. Windows users need no Python. The zip holds the scripts too, for Mac and Linux.

## Tests on the PC

```
python -B sd-tools/tests.py [-exe SDTOOLS.EXE] [NAME ...]
```

`tests.py` starts x16emu R49 with an image, types commands and reads what the X16 prints. x16emu writes to the image it opens,
so each test runs on its own image or a copy. `-exe` runs the tests with the exe of an unpacked zip, which has `files/` and
`downloads/` beside it.

| Test | Passes when |
|---|---|
| `same-6502dos`, `same-x16`, `same-veranda` | `6502DOS.IMG`, `X16.IMG` and `VERANDA.IMG` go through `image.py` with every file, date, label and mark the same |
| `size-64` to `size-2048` | 7-Zip finds no error. The X16's ROM and 6502DOS read the first and the last file and write one, `CHKDSK` finds no error, and all other files stay the same. |
| `names`, `damage` | Names that need care go in and out. 14 damaged images give an error. |
| `full` | Everything with the standard card gives 512 MB, and 7-Zip finds each file of the standard card |
| `own` | A file of the user's folder prints the same on the X16, with a long name and in a folder |
| `gpc` | GPC compiles a program on the image, the program prints its lines, and every other file is the same |
| `xfmgr`, `veranda` | They start and leave a picture in `build/sdpics/`, for someone to look at |
| `programs` | All programs of `samples/` are in `/X16BM`, and one starts |
| `from` | An image that is there gets more files and keeps its settings, its size, its label and a `.bak` |
| `6502dos` | A card of 6502DOS with the user's files and the test programs runs a batch file of theirs and `NETSTAT`, and a new 6502DOS keeps the settings |
| `refused`, `stopped` | An error or a stop leaves the image that was there as it was |
| `downloads` | A new release, no network, GitHub's limit, a cut or wrong download, and a no to the license |
| `window` | The window makes images for both systems, adds files to one, stops and says what is missing |

## Traps

- Windows cannot store some names that an image can hold, such as `CON`. The files of an image never go through a folder on
  the PC.
- `sd-tools` leaves out names that start with a dot, in a zip and in the user's folder. In an image that is there, they stay.
- A program that GPC 1.2.0 compiles needs an `END`. Without one it prints its output and then runs into `$FFFF`.
- A line of BASIC typed on the X16 holds 80 characters.
- `DOS"$/X16BM"` lists nothing. `DOS"CD:/X16BM"` and then `DOS"$"` lists the folder.
- `SDTOOLS.EXE` has no output in a command window. With `> FILE` it has.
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

- The largest image that is run on the Pi has 337 MB. One of 512 MB is not run there.
- An image written to a real SD card for a real X16 is not tested.
- The scripts are not run on a Mac. On Ubuntu 26.04 the switches and the window work.
