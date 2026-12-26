# The drop folder

All five steps are built.

The user copies files into a folder on the Pi's card, in any PC or Mac. When the Pi starts, it copies them into the X16's
card image. No program on the PC is needed.

## What the user sees

- The folder has the image's name without `.IMG`, in the root of the Pi's card. `6502DOS` goes into `6502DOS.IMG`, `X16` into
  `X16.IMG`, and `GAMES` into `GAMES.IMG`. A folder with no image of its name is left alone, such as `licenses`.
- Folders inside it keep their place: `X16/DEMOS/HELLO.PRG` becomes `/DEMOS/HELLO.PRG` on the X16's card. A folder with no file
  in it is not copied and stays.
- The Pi copies before the boot menu and shows a line for each image, such as "6502DOS.IMG: 3 files copied". With no folder or
  an empty one it shows nothing.
- The Pi reads each file back from the image. After that it deletes the file from the folder, and each folder inside it that is
  empty then. The folder itself stays for the next time.
- A file that is already in the image under that name is replaced. The image needs room for both. A read-only file in the image
  is not replaced.
- When a file does not fit or does not read back the same, it stays in the folder, and the screen names it and says why. It
  names five files for each image, and then says how many stay.
- A new file keeps its date. The image and new folders get the date of the X16's clock.
- Names that start with a dot, `Thumbs.db` and `desktop.ini` are left out. PCs and Macs make them.

To get files out of an image, open it with 7-Zip on a PC. That works today.

## How it works

- FatFs, which reads the Pi's card, also reads and writes the image. `host/circle/drop.cpp` has a Circle device whose `Seek`,
  `Read`, `Write` and `GetSize` go to the image file. It lists once where the pieces of the file are on the Pi's card, and then
  reads and writes those sectors. Its name is `nvme1`, so FatFs calls it `NVME:`. The kernel has no NVMe driver, so nothing
  else takes that name.
- `core/` and Circle do not change. `CKernel::Run` calls `DropFolders` after `ClockLoad` and before `BootMenu`. The
  image is closed again before the core opens it.

## Traps

- FatFs does not mount an image with fewer than 65,526 clusters. `payload/6502DOS.IMG` has 6,016. The one in the zip has 126,976, and an
  old one gives the message "6502DOS.IMG: it is too small for that, an image needs 64 MB".
- FatFs mounts an image that is cut off after its first file table. Its size is then larger than its file. `mount` in
  `drop.cpp` compares the two.
- FatFs knows the characters of code page 850. A file whose long name has others, such as Cyrillic ones, goes into the image
  under its short name, such as `_~1.PRG`.
- The image stores a count of its free clusters, and the count can be wrong. `mount` sets it to a value that is not possible,
  and `f_getfree` then reads the whole file table, 0.2 s in QEMU for 337 MB.
- FatFs's `diskio.cpp` has one shared buffer for data that is not word aligned. A write to the image leads to a write to
  the card inside it, so the buffers in `drop.cpp` are aligned.
- `f_lseek` back in a file starts at the file's first cluster and reads the card's file table up to the place. With it, 101
  small files into an image of 337 MB take 74 s in QEMU. With the list of pieces they take 11 to 13 s.
- The Pi's power can go while it copies. The files that are not in the image yet are then still in the folder. The image can
  have a file `DROP.TMP`, which the next copy writes over, and clusters that no file uses.

## Steps

| # | Step | Checked by |
|---|---|---|
| 1 | The device. The kernel mounts `X16.IMG` and logs its free space. | QEMU |
| 2 | The copy, the reading back and the deleting. | QEMU: folders, long names, a full image, a file that is there already, no image, a small image. The image is then read on the PC with `mksd.py` and 7-Zip. |
| 3 | The speed. | The Pi 4, with a file of 1 MB and with 100 small ones |
| 4 | A `6502DOS.IMG` of 64 MB in the zip, with the same files. The script that makes the zip makes it from `payload/6502DOS.IMG`, which stays at 4 MB in Git. The zip grows by 63 KB. | 6502DOS on the PC and on the Pi 4 |
| 5 | The texts: the drop folder in `INSTALL.TXT` and `README.md`, and how to make an old `6502DOS.IMG` bigger. `INSTALL.TXT` does it in the window of sd-tools, and `README.md` with `sdtools.py 6502DOS.IMG -from 6502DOS.IMG -size 64`. | The user |

## Open

- On the Pi 4 a file of 1 MB and 100 small ones take 10 to 20 s with a slow card of 8 GB. That is the user's guess, not a
  measured time.
- `CHKDSK` in 6502DOS takes about 6 s on the zip's image of 64 MB on the Pi 4 and shows nothing meanwhile.
