"""Make an SD card image for the X16.

    sdtools.py IMAGE [-from IMAGE] [-card] [-veranda] [-xfmgr] [-gpc] [-tests] [-6502dos]
               [-files FOLDER] [-size MB] [-label TEXT]

Without IMAGE the window opens. The image works in x16emu, with -sdcard IMAGE, and in X16BareMetal.

An example, a card with the X16's files, the file manager and the compiler:

    sdtools.py X16.IMG -card -xfmgr -gpc -size 512

An image that is there under the name IMAGE stays as IMAGE.bak, over the IMAGE.bak before it. Exit
status 1 when no image is made.
"""

import argparse
import os
import shutil
import sys

import image
import sources
from image import ImageError

X16_LABEL = "X16 CARD"
DOS_LABEL = "6502DOS"


class Stopped(Exception):
    """The user stopped the work."""


class Job:
    """What the user picked. The window and the switches both fill one in. size and label are None for
    the choice of sd-tools."""

    def __init__(self, path):
        self.path = path
        self.start = None               # an image that is there
        self.card = self.veranda = self.xfmgr = self.gpc = self.tests = self.dos = False
        self.files = None               # the user's folder
        self.size = None
        self.label = None

    @property
    def for_x16(self):
        return self.card or self.veranda or self.xfmgr or self.gpc or self.tests


def build(job, say, progress, ask):
    """Make the image of job and return its size in megabytes.

    say(text) gets lines for the user, progress(done, total) counts bytes and can raise Stopped, and
    ask(text) shows a license and returns True for a yes. An ImageError or an OSError says why there is
    no image. The image that was there is then as it was.
    """
    if not job.path:
        raise ImageError("The image has no name")
    path = os.path.abspath(job.path)
    if os.path.isdir(path):
        raise ImageError(f"{path} is a folder. Give the image a name.")
    if not os.path.isdir(os.path.dirname(path)):
        raise ImageError(f"There is no folder {os.path.dirname(path)}")
    if job.dos and job.for_x16:
        raise ImageError("6502DOS and the files for the X16's ROM each need an image of their own")
    if job.label is not None:
        image.label_bytes(job.label)
    new, opened = path + ".new", []
    try:
        root, label, least = image.new_root(), DOS_LABEL if job.dos else X16_LABEL, 0
        if job.start:
            start = image.Image(job.start)
            opened.append(start)
            root, label = start.root, start.label
            count = sum(not entry.is_folder for _, entry in image.files(root))
            least = os.path.getsize(job.start) / image.MEGABYTE
            say(f"{job.start}: {count:,} files")
            if sources.is_dos(root) and job.for_x16:
                raise ImageError(f"{job.start} is a card of 6502DOS. The files for the X16's ROM need an image "
                                 "of their own.")
            if job.dos and count and not sources.is_dos(root):
                raise ImageError(f"{job.start} is not a card of 6502DOS, which needs an image of its own")
        add_sources(job, root, path, opened, say, progress, ask)
        if not job.start:
            image.sort(root)

        size = pick_size(job, root, least)
        if job.label is not None:
            label = job.label
        room = shutil.disk_usage(os.path.dirname(path)).free // image.MEGABYTE
        if room < size + 1:
            raise ImageError(f"The disk has {room:,} MB free. The image needs {size:,} MB.")

        total = 2 * sum(entry.size for _, entry in image.files(root))
        done = 0

        def count_bytes(count):
            nonlocal done
            done += count
            progress(done, total)

        say(f"Writing {size:,} MB")
        image.write(root, new, size, label, count_bytes)
        say("Reading it back")
        wrong = image.compare(root, new, label, count_bytes)
        if wrong:
            raise ImageError("Not the same in the image: " + ", ".join(wrong[:20]))
        for source in opened:           # The image can have the name of the one it started from.
            source.close()
        old = os.path.exists(path)
        image.install(new, path)
        if old:
            say(f"The image before it is now {path}.bak")
        count = sum(not entry.is_folder for _, entry in image.files(root))
        say(f"{path}: {count:,} files, {size:,} MB, all read back the same")
        return size
    finally:
        for source in opened:
            source.close()
        if os.path.exists(new):
            os.remove(new)


def add_sources(job, root, path, opened, say, progress, ask):
    site = sources.Site(say, progress, ask)
    reports = []
    for wanted, source in ((job.card, sources.standard_card), (job.veranda, sources.veranda),
                           (job.xfmgr, sources.xfmgr), (job.gpc, sources.gpc)):
        if wanted:
            reports.append(source(root, site))
            tell(reports[-1], say)
    if job.tests:
        tell(sources.test_programs(root), say)
    if job.dos:
        tell(sources.dos(root, opened), say)
    if job.files:
        mine = (path, path + ".bak", path + ".new", job.start or path)
        tell(sources.own_files(root, job.files, mine), say)


def tell(report, say):
    say(f"{report.text}: {report.count:,} files")
    for path in report.replaced:
        say(f"  Replaced: {path}")
    for path in report.kept:
        say(f"  Kept the card's own: {path}")


def pick_size(job, root, least):
    """Return the size of the image in megabytes. least is the size of the image it starts from."""
    if job.size is None:
        best = image.best_size(root)
        return max([best] + [size for size in image.SIZES if size >= least][:1])
    if job.size not in image.SIZES:
        raise ImageError(f"The size is one of {', '.join(map(str, image.SIZES))} MB")
    if image.fits(root)[job.size] < 0:
        raise ImageError(f"The files do not fit on {job.size} MB. {image.best_size(root)} MB is enough.")
    return job.size


# The switches

def switches(arguments):
    parser = argparse.ArgumentParser(
        prog="sdtools", description="Make an SD card image for the X16. Without IMAGE the window opens.")
    parser.add_argument("image", nargs="?", metavar="IMAGE", help="the image to make, such as X16.IMG")
    parser.add_argument("-from", dest="start", metavar="IMAGE", help="add to the files of this image")
    parser.add_argument("-card", action="store_true", help="the X16's standard card")
    parser.add_argument("-veranda", action="store_true", help="Veranda, a graphical desktop")
    parser.add_argument("-xfmgr", action="store_true", help="XFMGR2, a file manager")
    parser.add_argument("-gpc", action="store_true", help="GPC, a BASIC compiler")
    parser.add_argument("-tests", action="store_true", help="test programs, in /X16BM")
    parser.add_argument("-6502dos", dest="dos", action="store_true",
                        help="the files of 6502DOS, without the five above")
    parser.add_argument("-files", metavar="FOLDER", help="the files of a folder on the PC")
    parser.add_argument("-size", type=int, metavar="MB", choices=image.SIZES,
                        help=f"{', '.join(map(str, image.SIZES))}; the default fits the files")
    parser.add_argument("-label", metavar="TEXT", help="the name of the card, up to 11 characters")
    return parser.parse_args(arguments)


class Console:
    """say, progress and ask of build() for a command window."""

    def __init__(self):
        self.shown = None

    def say(self, text):
        if self.shown is not None:
            print()
            self.shown = None
        encoding = sys.stdout.encoding or "ascii"
        print(text.encode(encoding, "backslashreplace").decode(encoding), flush=True)

    def progress(self, done, total):
        percent = 100 * done // total if total else 100
        if sys.stdout.isatty() and percent != self.shown:
            print(f"\r  {percent} %", end="", flush=True)
            self.shown = percent

    def ask(self, text):
        self.say(text)
        try:
            answer = input("Do you accept this license? [y/N] ")
        except EOFError:
            print()
            answer = ""
        return answer.strip().lower() in ("y", "yes")


def main():
    if len(sys.argv) == 1:
        import window
        window.main()
        return
    picked = switches(sys.argv[1:])
    if not picked.image:
        sys.exit("sdtools: IMAGE is missing, the name of the image to make")
    job = Job(picked.image)
    for name in ("start", "card", "veranda", "xfmgr", "gpc", "tests", "dos", "files", "size", "label"):
        setattr(job, name, getattr(picked, name))
    console = Console()
    try:
        build(job, console.say, console.progress, console.ask)
    except (ImageError, OSError) as error:
        console.say(f"sdtools: {error}")
        sys.exit(1)
    except KeyboardInterrupt:
        console.say("Stopped. No image is made.")
        sys.exit(1)


if __name__ == "__main__":
    main()
