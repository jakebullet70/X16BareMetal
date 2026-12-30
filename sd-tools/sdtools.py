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
import sys

import cards
import image
from image import ImageError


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
                        help="the files of 6502DOS. Of the five above, only -tests goes with them.")
    parser.add_argument("-files", metavar="FOLDER", help="the files of a folder on the PC")
    parser.add_argument("-size", type=int, metavar="MB", choices=image.SIZES,
                        help=f"{', '.join(map(str, image.SIZES))}; the default fits the files")
    parser.add_argument("-label", metavar="TEXT", help="the name of the card, up to 11 characters")
    return parser.parse_args(arguments)


class Console:
    """say, progress and ask of cards.build() for a command window."""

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
        if sys.stdout.isatty() and percent != (self.shown or 0):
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
    # SDTOOLS.EXE in a command window has none of the three. Its exit status tells what it did.
    for name in ("stdin", "stdout", "stderr"):
        if getattr(sys, name) is None:
            setattr(sys, name, open(os.devnull, "r" if name == "stdin" else "w", encoding="utf-8"))
    picked = switches(sys.argv[1:])
    if not picked.image:
        sys.exit("sdtools: IMAGE is missing, the name of the image to make")
    job = cards.Job(picked.image)
    for name in ("start", "card", "veranda", "xfmgr", "gpc", "tests", "dos", "files", "size", "label"):
        setattr(job, name, getattr(picked, name))
    console = Console()
    try:
        cards.build(job, console.say, console.progress, console.ask)
    except (ImageError, OSError) as error:
        console.say(f"sdtools: {error}")
        sys.exit(1)
    except KeyboardInterrupt:
        console.say("Stopped. No image is made.")
        sys.exit(1)


if __name__ == "__main__":
    main()
