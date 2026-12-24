# The drop folder

Step 1 is built. The other steps are a plan.

The user copies files into a folder on the Pi's card, in any PC or Mac. When the Pi starts, it copies them into the X16's
card image. No program on the PC is needed.

## What the user sees

- The folder has the image's name without `.IMG`, in the root of the Pi's card. `SD` goes into `SD.IMG`, `X16` into
  `X16.IMG`, and `GAMES` into `GAMES.IMG`. A folder with no image of its name is left alone, such as `licenses`.
- Folders inside it keep their place: `X16/DEMOS/HELLO.PRG` becomes `/DEMOS/HELLO.PRG` on the X16's card.
- The Pi copies before the boot menu and shows a line for each image, such as "SD.IMG: 3 files copied". With no folder or
  an empty one it shows nothing.
- The Pi reads each file back from the image. After that it deletes the file from the folder. The folder stays, empty, for
  the next time.
- A file that is already in the image under that name is replaced.
- When a file does not fit or does not read back the same, it stays in the folder, and the screen names it.
- Names that start with a dot, `Thumbs.db` and `desktop.ini` are left out. PCs and Macs make them.

To get files out of an image, open it with 7-Zip on a PC. That works today.

## How it works

- FatFs, which reads the Pi's card, also reads and writes the image. A new file, `host/circle/drop.cpp`, has a Circle
  device whose `Seek`, `Read`, `Write` and `GetSize` go to the image file. Its name is `nvme1`, so FatFs calls it `NVME:`.
  The kernel has no NVMe driver, so nothing else takes that name.
- `core/` and Circle do not change. `CKernel::Run` calls the new function after `SettingsLoad` and before `BootMenu`. The
  image is closed again before the core opens it.

## Traps

- FatFs does not mount an image with fewer than 65,526 clusters. `SD.IMG` has 6,016. The zip gets a bigger one, and an old
  one gives the message "SD.IMG is too small for the folder SD".
- FatFs mounts an image that is cut off after its first file table. Its size is then larger than its file. The copy must
  compare the two before it writes, because `f_lseek` past the end of a file open for writing makes the file longer.
- `f_getfree` returns the count of free clusters that the image has stored. An image without that count takes 0.2 s in QEMU
  for 337 MB, because FatFs reads the whole file table.
- FatFs's `diskio.cpp` has one shared buffer for data that is not word aligned. A write to the image leads to a write to
  the card inside it, so the buffers in `drop.cpp` are aligned.
- The Pi's power can go while it copies. The files are then still in the folder, and the image can have a fault. The same
  holds today while the X16 writes.

## Steps

| # | Step | Checked by |
|---|---|---|
| 1 | The device. The kernel mounts `X16.IMG` and logs its free space. | QEMU |
| 2 | The copy, the reading back and the deleting. | QEMU: folders, long names, a full image, a file that is there already, no image, a small image. The image is then read on the PC with `mksd.py` and 7-Zip. |
| 3 | The speed. | The Pi 4, with a file of 1 MB and with 100 small ones |
| 4 | An `SD.IMG` of 64 MB in the zip, with the same files. The script that makes the zip makes it from `payload/SD.IMG`, which stays at 4 MB in Git. The zip grows by 63 KB. | 6502DOS on the PC and on the Pi 4 |
| 5 | The texts: the drop folder in `INSTALL.TXT` and `README.md`, and how to make an old `SD.IMG` bigger: `SDTOOLS NEW.IMG -from SD.IMG -size 64`. | The user |

## Open

- The speed of the copy on the Pi 4 is not known until step 3.
- 6502DOS runs on an image of 64 MB in x16emu. It is not yet run on one on the Pi.
