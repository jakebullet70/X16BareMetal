"""Make an image from what the user picked. sdtools.py has the switches for it and window.py the window.

    job = Job("X16.IMG")
    job.xfmgr = job.gpc = True
    build(job, print, lambda done, total: None, lambda text: False)
"""

import os
import shutil

import image
import sources
from image import ImageError

X16_LABEL = "X16 CARD"
DOS_LABEL = "6502DOS"
NAMES_SHOWN = 20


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
        return self.card or self.veranda or self.xfmgr or self.gpc


def build(job, say, progress, ask):
    """Make the image of job and return its size in megabytes.

    say(text) gets lines for the user, progress(done, total) counts bytes and can raise Stopped, and
    ask(text) shows a license and returns True for a yes. progress() is also called while GitHub does not
    answer, with the same bytes again. An ImageError or an OSError says why there is no image. The image
    that was there is then as it was.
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
    site = sources.Site(say, progress, ask, opened)
    reports = []
    for wanted, source in ((job.card, sources.standard_card), (job.veranda, sources.veranda),
                           (job.xfmgr, sources.xfmgr), (job.gpc, sources.gpc)):
        if wanted:
            reports.append(source(root, site))
            tell(reports[-1], say)
    if job.tests:
        tell(sources.test_programs(root, job.dos or sources.is_dos(root)), say)
    if job.dos:
        tell(sources.dos(root, opened), say)
    if job.files:
        mine = (path, path + ".bak", path + ".new", job.start or path)
        tell(sources.own_files(root, job.files, mine), say)


def tell(report, say):
    say(f"{report.text}: {report.count:,} files")
    for what, paths in (("Replaced", report.replaced), ("Kept the card's own", report.kept)):
        for path in paths[:NAMES_SHOWN]:
            say(f"  {what}: {path}")
        if len(paths) > NAMES_SHOWN:
            say(f"  {what}: {len(paths) - NAMES_SHOWN:,} more")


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
