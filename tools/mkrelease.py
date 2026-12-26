"""Make the release zip for the Pi 4.

    python tools/mkrelease.py VERSION

VERSION is part of the zip's name, as in 0.1.0-beta1. The zip is
build/release/X16BareMetal-VERSION-pi4.zip. Its files go in the root of a FAT32 card as they are.

The zip holds only the files named below: the Pi's boot files, the kernel, config.txt, x16bm.txt,
6502DOS, release/INSTALL.TXT, LICENSE and the notices of every part. It never holds the stock X16
ROM, a Wi-Fi password or a file from a card.

6502DOS.IMG in the zip has the files of payload/6502DOS.IMG in an image of CARD_MEGABYTES. The Pi's drop folder
does not fill a smaller one.

The script does not build the kernel. It stops when a file in core/, host/ or stub/ is newer than
the kernel or is not committed.

Change release/INSTALL.TXT too for a new version: it names the version and the Git tag.
"""

import hashlib
import os
import re
import subprocess
import sys
import tempfile
import zipfile

from mkcard import PI4, ROOT, X16_CARD, read

sys.path.append(os.path.join(ROOT, "sd-tools"))
import image

CARD_MEGABYTES = 64

STDLIB = "upstream/circle-stdlib/"
CIRCLE = STDLIB + "libs/circle/"
NEWLIB = STDLIB + "libs/circle-newlib/"
CODE = ("core", "host", "stub")

boot, config, kernel, build = PI4
KERNEL = f"{build}/{kernel}"

FILES = {os.path.basename(path): path for path in boot}
FILES.update({
    kernel: KERNEL,
    "config.txt": config,
    "x16bm.txt": "host/circle/x16bm.txt",
    "6502DOS.ROM": "payload/6502DOS.ROM",
    X16_CARD: "payload/6502DOS.IMG",
    "INSTALL.TXT": "release/INSTALL.TXT",
    "LICENSE": "LICENSE",
    "licenses/x16-emulator.txt": "core/LICENSE",
    "licenses/netcard.txt": "release/netcard.txt",
    "licenses/ymfm.txt": "core/extern/ymfm/LICENSE",
    "licenses/6502DOS.txt": "payload/LICENSE",
    "licenses/6502DOS-notice.txt": "payload/NOTICE",
    "licenses/newlib.txt": NEWLIB + "COPYING.NEWLIB",
    "licenses/libgloss.txt": NEWLIB + "COPYING.LIBGLOSS",
    "licenses/fatfs.txt": CIRCLE + "addon/fatfs/LICENSE.txt",
    "licenses/wpa_supplicant.txt": CIRCLE + "addon/wlan/hostap/README",
    "licenses/plan9.txt": "release/plan9.txt",
    "licenses/plan9-circle.txt": CIRCLE + "addon/wlan/Plan9License",
})

# These notices are the comment at the start of a source file, up to the line given.
HEADERS = {
    "licenses/circle-emmc.txt": (CIRCLE + "addon/SDCard/emmc.cpp", b"// THE SOFTWARE."),
    "licenses/armstub.txt": (CIRCLE + "boot/armstub/armstub8.S", b"POSSIBILITY OF SUCH DAMAGE."),
}


def source(path):
    return os.path.join(ROOT, path)


def check_kernel():
    """Exit when the kernel can differ from the committed code."""
    changed = subprocess.run(["git", "status", "--porcelain", "--", *CODE], cwd=ROOT,
                             capture_output=True, text=True, check=True).stdout
    if changed:
        sys.exit("Not committed:\n" + changed)
    built = os.path.getmtime(source(KERNEL))
    for folder in CODE:
        for path, _, names in os.walk(source(folder)):
            for name in names:
                if os.path.getmtime(os.path.join(path, name)) > built:
                    sys.exit(f"{os.path.join(path, name)} is newer than {KERNEL}")


def resize(path, megabytes):
    """Return the bytes of an image of megabytes with the label, files and dates of the one at path."""
    with tempfile.TemporaryDirectory() as folder, image.Image(path) as card:
        new = os.path.join(folder, X16_CARD)
        image.write(card.root, new, megabytes, card.label)
        wrong = image.compare(card.root, new, card.label)
        if wrong:
            sys.exit(f"{X16_CARD} is not the same after the resize: " + ", ".join(wrong[:20]))
        return read(new)


def main():
    if len(sys.argv) != 2 or not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(-[a-z0-9]+)?", sys.argv[1]):
        sys.exit("Usage: python tools/mkrelease.py VERSION, as in 0.1.0-beta1")
    version = sys.argv[1]
    if f"v{version}.".encode() not in read(source("release/INSTALL.TXT")):
        sys.exit(f"release/INSTALL.TXT does not name the tag v{version}")
    check_kernel()

    files = {name: read(source(path)) for name, path in FILES.items()}
    files[X16_CARD] = resize(source(FILES[X16_CARD]), CARD_MEGABYTES)
    for name, (path, last) in HEADERS.items():
        data = read(source(path))
        end = data.index(last) + len(last)
        files[name] = data[:end] + b"\n"
    for name in files:
        if name.endswith((".TXT", ".txt")) or name == "LICENSE":
            files[name] = files[name].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")

    target = source(f"build/release/X16BareMetal-{version}-pi4.zip")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in files.items():
            archive.writestr(name, data)

    with zipfile.ZipFile(target) as archive:
        if sorted(archive.namelist()) != sorted(files):
            sys.exit("The zip's list of files is wrong")
        for name, data in files.items():
            if archive.read(name) != data:
                sys.exit(f"{name} reads back wrong")
            print(f"{len(data):>10,}  {name}")
    data = read(target)
    print(f"\n{target}\n{len(data):,} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}")


if __name__ == "__main__":
    try:
        main()
    except image.ImageError as error:
        sys.exit(str(error))
