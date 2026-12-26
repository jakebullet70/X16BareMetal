"""Make or update the Pi's SD card.

    python tools/mkcard.py CARD [-pi3] [-timing]

CARD is a removable FAT32 drive, such as M:, or a folder. A folder must be new, empty, or hold a
card made earlier. The card gets the Pi's boot files, config.txt, the kernel and 6502DOS.ROM. It is
for the Pi 4, or for the Pi 3B with -pi3. With -timing it gets the kernel built with TIMING=1 under
its own name, and config.txt boots that one.

6502DOS.IMG, the X16's card, holds the user's files. It is copied from payload/ when the card has none.
x16bm.txt, the settings, is copied when the card has none. A 6502DOS.IMG or an x16bm.txt on the card is
never written. No file is deleted. The stock X16 ROM goes on the card as X16.ROM when it is in
build/rom/; it is not part of this project.

A card's own screen mode, the lines hdmi_group and hdmi_mode of its config.txt, goes into the new
config.txt. Delete config.txt from the card to get the project's mode. A config.txt that differs is
kept as config.bak, over the config.bak before it.

A file that is already the same is not written. Then every file is read back past Windows' cache
and compared. The script does not format a card or build a kernel.

Exit status 1 when something is missing, CARD is refused, or a file does not read back the same.
"""

import argparse
import ctypes
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIRMWARE = "build/firmware/"
ARMSTUB = "upstream/circle-stdlib/libs/circle/boot/armstub/armstub8-rpi4.bin"
X16_CARD = "6502DOS.IMG"
SETTINGS = "x16bm.txt"
X16_ROM = "build/rom/X16.ROM"
REMOVABLE = 2                       # GetDriveTypeW's value for a removable drive
MODE = (rb"(?m)^hdmi_group=\d+", rb"(?m)^hdmi_mode=\d+")

# For each Pi: its boot files, its config file, its kernel's name, and its build folder.
PI4 = ([FIRMWARE + "start4.elf", FIRMWARE + "fixup4.dat", FIRMWARE + "bcm2711-rpi-4-b.dtb",
        FIRMWARE + "LICENCE.broadcom", ARMSTUB],
       "host/circle/config.txt", "kernel8-rpi4.img", "build/circle")
PI3 = ([FIRMWARE + "bootcode.bin", FIRMWARE + "start.elf", FIRMWARE + "fixup.dat",
        FIRMWARE + "LICENCE.broadcom"],
       "host/circle/config-pi3.txt", "kernel8.img", "build/circle-pi3")


def read(path):
    with open(path, "rb") as file:
        return file.read()


def write(path, data):
    """Write data to path through a temporary file, so a failed write leaves the old file."""
    temporary = path + ".new"
    with open(temporary, "wb") as file:
        file.write(data)
        file.flush()
        os.fsync(file.fileno())
    os.replace(temporary, path)


def keep_mode(new, old):
    """Return new, a config.txt, with the screen mode of old. When old lacks one of the two lines,
    return new as it is: a group and a mode only mean something together."""
    found = [re.findall(line, old) for line in MODE]
    if all(found):
        for line, values in zip(MODE, found):
            new = re.sub(line, values[-1], new)
    return new


def card_folder(name):
    """Return the folder of the card called name, or exit when it is not safe to write to."""
    if len(name) == 2 and name[1] == ":":
        name += "\\"                # M: alone is the current folder of M:
    card = os.path.abspath(name)
    if os.path.dirname(card) == card:
        kernel32 = ctypes.windll.kernel32
        if not os.path.isdir(card):
            sys.exit(f"{card} has no card in it")
        if kernel32.GetDriveTypeW(card) != REMOVABLE:
            sys.exit(f"{card} is not a removable drive")
        system = ctypes.create_unicode_buffer(32)
        kernel32.GetVolumeInformationW(card, None, 0, None, None, None, system, len(system))
        if system.value != "FAT32":
            sys.exit(f"{card} is not FAT32")
    elif os.path.isdir(card):
        names = os.listdir(card)
        if names and not ("6502DOS.ROM" in names and "config.txt" in names):
            sys.exit(f"{card} is not empty and is not a card")
    else:
        os.mkdir(card)
    return card


def read_back(card, files):
    """Return the names in files whose bytes on the card differ. robocopy's /J skips the cache."""
    with tempfile.TemporaryDirectory() as folder:
        # A drive root ends in \\, which would escape the closing quote; the dot prevents it.
        result = subprocess.run(["robocopy", os.path.join(card, "."), folder, *files,
                                 "/J", "/R:1", "/W:1"], capture_output=True)
        if result.returncode >= 8:
            print("robocopy could not read every file")
        bad = []
        for name, data in files.items():
            copy = os.path.join(folder, name)
            if not os.path.exists(copy) or read(copy) != data:
                bad.append(name)
        return bad


def main():
    parser = argparse.ArgumentParser(description="Make or update the Pi's SD card.")
    parser.add_argument("card", help="a removable FAT32 drive, such as M:, or a folder")
    parser.add_argument("-pi3", action="store_true", help="for the Pi 3B; the default is the Pi 4")
    parser.add_argument("-timing", action="store_true", help="boot the kernel built with TIMING=1")
    args = parser.parse_args()

    boot, config, kernel, build = PI3 if args.pi3 else PI4
    kernel_source = f"{build}{'-timing' if args.timing else ''}/{kernel}"
    sources = {os.path.basename(path): path for path in boot}
    sources["6502DOS.ROM"] = "payload/6502DOS.ROM"
    sources["config.txt"] = config
    kernel_name = kernel.replace(".img", "-timing.img") if args.timing else kernel
    sources[kernel_name] = kernel_source
    sources[X16_CARD] = "payload/6502DOS.IMG"
    sources[SETTINGS] = "host/circle/x16bm.txt"
    if os.path.isfile(os.path.join(ROOT, X16_ROM)):
        sources["X16.ROM"] = X16_ROM

    # Every source is read before the card is touched.
    sources = {name: os.path.normpath(os.path.join(ROOT, path)) for name, path in sources.items()}
    missing = [path for path in sources.values() if not os.path.isfile(path)]
    if missing:
        sys.exit("Missing:\n  " + "\n  ".join(missing))
    files = {name: read(path) for name, path in sources.items()}
    if args.timing:
        line = b"\nkernel=" + kernel.encode()
        if files["config.txt"].count(line) != 1:
            sys.exit(f"{config} has no single line kernel={kernel}")
        files["config.txt"] = files["config.txt"].replace(
            line, b"\nkernel=" + kernel_name.encode())

    card = card_folder(args.card)
    other = "start4.elf" if args.pi3 else "bootcode.bin"
    if os.path.exists(os.path.join(card, other)):
        sys.exit(f"{card} is a card for the other Pi: it holds {other}")
    built = time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(sources[kernel_name])))
    print(f"{card}: Pi {'3B' if args.pi3 else '4'}, boots {kernel_name}, built {built}")

    for name in (X16_CARD, SETTINGS):
        if os.path.exists(os.path.join(card, name)):
            del files[name]
            print(f"  kept     {name}")
    if os.path.exists(os.path.join(card, "config.txt")):
        kept = keep_mode(files["config.txt"], read(os.path.join(card, "config.txt")))
        if kept != files["config.txt"]:
            files["config.txt"] = kept
            print("  kept     the screen mode in config.txt")
    for name, data in files.items():
        path = os.path.join(card, name)
        old = read(path) if os.path.exists(path) else None
        if old == data:
            print(f"  same     {name}")
            continue
        if old is not None and name == "config.txt":
            write(os.path.join(card, "config.bak"), old)
        write(path, data)
        print(f"  {'new     ' if old is None else 'replaced'} {name}")

    bad = read_back(card, files)
    if bad:
        sys.exit("Read back wrong: " + ", ".join(bad))
    print(f"Read back {len(files)} files, all the same.")


if __name__ == "__main__":
    try:
        main()
    except OSError as error:
        sys.exit(str(error))
