"""Make an SD card image for the X16's own ROM: the X16's standard card and the project's samples.

    python tools/mkx16card.py [IMAGE] [-xfmgr ZIP] [-zip ZIP]

IMAGE is build/X16.IMG when it is not given. An IMAGE that is there stays as IMAGE.bak, over the
IMAGE.bak before it. The image is 337,265,664 bytes, has the label X16 CARD and holds:

    /           sdcard_root of github.com/cx16forum/sdcard, the X16's standard card
    /X16BM      the programs of samples/, as .PRG files
    /XFMGR, /XT the file manager XFMGR2 and its launcher, with -xfmgr
    /VERANDA, /DOCUMENTS
                the desktop Veranda, its Shop programs and its examples, after a yes to the question

The script asks whether to download Veranda. Enter, or a run with no keyboard, is a no.

-xfmgr ZIP names a release zip of XFMGR2, such as XFMGR-197.ZIP. The files go where its installer puts
them.

The script downloads the standard card's newest files to build/sdcard-main.zip. -zip ZIP takes a zip
from an earlier run in their place. Veranda is always the newest release from GitHub.

The samples need the keywords in the X16's ROM: build/rom/X16.ROM, which is rom.bin of an x16emu
release.

The standard card's license allows a download for one's own use. It does not allow its files in
another collection. Keep the image and the zip out of Git and out of a release.

Exit status 1 when something is missing or a file does not read back from the image the same.
"""

import argparse
import json
import os
import subprocess
import sys
import tempfile
import time
import urllib.request
import zipfile

import mksd
from mkcard import ROOT, X16_ROM, read

URL = "https://github.com/cx16forum/sdcard/archive/refs/heads/main.zip"
DOWNLOAD = "build/sdcard-main.zip"
SAMPLES = "X16BM"
XFMGR = "XFMGR"
XFMGR_ZIP = "INST-XFMGR/"
XFMGR_SKIP = ("INSTALL.PRG", "LICENSE", "README.md")
# The BASIC program 10 LOAD"/XFMGR/XFMGR.PRG", as XFMGR2's installer writes it.
XT = b'\x01\x08\x19\x08\x0a\x00\x93"/XFMGR/XFMGR.PRG"\x00\x00\x00'
VERANDA_RELEASE = "https://api.github.com/repos/veranda-x16/veranda/releases/latest"
VERANDA_ZIPS = ("sdcard.zip", "shop-programs.zip")
VERANDA_FOLDERS = ("VERANDA", "DOCUMENTS")      # The zips' folder PC has programs for a PC.
CLUSTER_SECTORS = 8
CLUSTERS = 81920                    # 320 MB. FAT32 needs 65525 clusters.
LABEL = "X16 CARD"
CHUNK = 1 << 20


def source(path):
    return os.path.join(ROOT, path)


def ask(question):
    """Return True for a yes. The answer is a no when there is no keyboard."""
    try:
        return input(f"{question} [y/N] ").strip().lower() in ("y", "yes")
    except EOFError:
        print()
        return False


def download(url, path):
    """Save url as path. GitHub does not always give the size before it sends the file."""
    print(f"Downloading {url}")
    with urllib.request.urlopen(url, timeout=60) as reply, open(path + ".new", "wb") as file:
        done = 0
        while data := reply.read(CHUNK):
            file.write(data)
            done += len(data)
            if done // (20 * CHUNK) != (done - len(data)) // (20 * CHUNK):
                print(f"  {done // CHUNK} MB", flush=True)
    os.replace(path + ".new", path)
    print(f"  {done:,} bytes")


def check_name(path, name):
    """Stop when a name in the zip path can point outside the card's folder."""
    folders = name.split("/")
    if ".." in folders or "" in folders or "\\" in name or ":" in name:
        sys.exit(f"{path} has a name that is not safe: {name!r}")


def standard_card(path):
    """Return the files of the standard card in the zip path, as {name: (data, time)}."""
    files = {}
    with zipfile.ZipFile(path) as archive:
        print(f"Standard card: commit {archive.comment.decode('ascii', 'replace')[:7]}")
        for entry in archive.infolist():
            # A name is TOP/sdcard_root/NAME. TOP has the branch in it.
            parts = entry.filename.split("/", 2)
            if entry.is_dir() or len(parts) < 3 or parts[1] != "sdcard_root":
                continue
            name = parts[2]
            check_name(path, name)
            # mksd leaves out every name that starts with a dot.
            if not any(folder.startswith(".") for folder in name.split("/")):
                files[name] = (archive.read(entry), entry.date_time)
    if not files:
        sys.exit(f"{path} has no folder sdcard_root")
    return files


def xfmgr(path):
    """Return the files that XFMGR2's installer makes from the release zip path."""
    files = {}
    with zipfile.ZipFile(path) as archive:
        for entry in archive.infolist():
            name = entry.filename.removeprefix(XFMGR_ZIP)
            if entry.is_dir() or name == entry.filename or "/" in name or name in XFMGR_SKIP:
                continue
            files[f"{XFMGR}/{name}"] = (archive.read(entry), entry.date_time)
    if f"{XFMGR}/XFMGR.PRG" not in files:
        sys.exit(f"{path} is not a release zip of XFMGR2")
    files["XT"] = (XT, files[f"{XFMGR}/XFMGR.PRG"][1])
    return files


def veranda():
    """Download Veranda's newest release and return its files for the X16."""
    with urllib.request.urlopen(VERANDA_RELEASE, timeout=60) as reply:
        release = json.load(reply)
    print(f"Veranda: {release['tag_name']}")
    files = {}
    for kind in VERANDA_ZIPS:
        urls = [asset["browser_download_url"] for asset in release["assets"]
                if asset["name"].endswith(f"-{kind}")]
        if len(urls) != 1:
            sys.exit(f"Veranda's release has {len(urls)} files that end in -{kind}")
        path = source(f"build/veranda-{kind}")
        download(urls[0], path)
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                name = entry.filename
                if not entry.is_dir() and name.split("/")[0] in VERANDA_FOLDERS:
                    check_name(path, name)
                    files[name] = (archive.read(entry), entry.date_time)
    if "VERANDA/VERANDA.PRG" not in files:
        sys.exit("Veranda's release has no VERANDA/VERANDA.PRG")
    return files


def samples(folder):
    """Return the programs of samples/, made in folder."""
    subprocess.run([sys.executable, source("tools/mkbas.py"), source(X16_ROM), source("samples"),
                    folder], check=True, stdout=subprocess.DEVNULL)
    now = time.localtime()[:6]
    return {f"{SAMPLES}/{name}": (read(os.path.join(folder, name)), now)
            for name in os.listdir(folder)}


def main():
    parser = argparse.ArgumentParser(description="Make an SD card image for the X16's own ROM.")
    parser.add_argument("image", nargs="?", default=source("build/X16.IMG"))
    parser.add_argument("-xfmgr", metavar="ZIP", help="a release zip of XFMGR2 to put on the card")
    parser.add_argument("-zip", metavar="ZIP", help="the standard card's zip from an earlier run")
    args = parser.parse_args()
    if not os.path.isfile(source(X16_ROM)):
        sys.exit(f"Missing: {X16_ROM}, which is rom.bin of an x16emu release")
    for path in (args.xfmgr, args.zip):
        if path and not os.path.isfile(path):
            sys.exit(f"Missing: {path}")

    with_veranda = ask("Download Veranda, the graphical desktop, too?")
    if not args.zip:
        args.zip = source(DOWNLOAD)
        download(URL, args.zip)
    files = standard_card(args.zip)
    print(f"  {len(files):,} files")

    new = args.image + ".new"
    with tempfile.TemporaryDirectory(dir=source("build"), prefix="x16card-") as work:
        extras = [samples(os.path.join(work, "samples"))]
        if args.xfmgr:
            extras.append(xfmgr(args.xfmgr))
        if with_veranda:
            extras.append(veranda())
        tops = {name.split("/")[0].upper() for name in files}
        for extra in extras:
            taken = tops & {name.split("/")[0] for name in extra}
            if taken:
                sys.exit(f"The standard card has a {taken.pop()} of its own")
            files.update(extra)
            print(f"Added: {len(extra)} files in {', '.join(sorted({n.split('/')[0] for n in extra}))}")

        card = os.path.join(work, "card")
        for name, (data, when) in files.items():
            path = os.path.join(card, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as file:
                file.write(data)
            seconds = time.mktime((*when, 0, 0, -1))
            os.utime(path, (seconds, seconds))
        mksd.make(card, new, CLUSTER_SECTORS, CLUSTERS, label=LABEL)

    # Some names that Windows cannot store get lost on the way without an error. This finds them.
    made = {name: data for name, data, _ in mksd.read(new) if data is not None}
    wrong = [name for name in files if made.get(name) != files[name][0]]
    if wrong or len(made) != len(files):
        os.remove(new)
        sys.exit("Not the same in the image: " + (", ".join(wrong[:20]) or "extra files"))
    if os.path.exists(args.image):
        os.replace(args.image, args.image + ".bak")
    os.replace(new, args.image)
    print(f"{args.image}\n{os.path.getsize(args.image):,} bytes, {len(files):,} files, all read back "
          "the same")


if __name__ == "__main__":
    main()
