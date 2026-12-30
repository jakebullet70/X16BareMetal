"""The files that go on a card: the downloads, the files beside the program and the user's folder.

Each source is a function that adds its files to a tree of image.py and returns a Report. The
downloads stay in the folder downloads/ beside the program. A download that is there is used again
while it is the newest one, and also when GitHub cannot be reached.

To add a source: write its function here, add it to Job and add_sources() in cards.py, give it a switch
in sdtools.py and a check box in window.py, and add it to docs/SDTOOLS.md and tests.py.
"""

import datetime
import hashlib
import http.client
import json
import os
import queue
import sys
import threading
import urllib.error
import urllib.request
import zipfile

import image
from image import ImageError

HERE = os.path.dirname(os.path.abspath(sys.executable if getattr(sys, "frozen", False) else __file__))
FILES = os.path.join(HERE, "files")             # mkfiles.py makes it.
DOWNLOADS = os.path.join(HERE, "downloads")
API = "https://api.github.com/repos/"
TIMEOUT = 30
STOP_CHECK = 0.1                                # seconds between two looks at Stop

CARD = "cx16forum/sdcard"
CARD_URL = f"https://github.com/{CARD}/archive/refs/heads/main.zip"
CARD_LICENSE_URL = f"https://raw.githubusercontent.com/{CARD}/main/LICENSE"
CARD_ZIP = "sdcard-main.zip"
CARD_BYTES = 126_000_000                        # GitHub does not say the size of this zip.
VERANDA = "veranda-x16/veranda"
VERANDA_ZIPS = ("-sdcard.zip", "-shop-programs.zip")
XFMGR = "jakebullet70/XFMGR2"
XFMGR_SKIP = {"INSTALL.PRG", "LICENSE", "README.MD"}
# The BASIC program 10 LOAD"/XFMGR/XFMGR.PRG", as XFMGR2's installer writes it.
XT = b'\x01\x08\x19\x08\x0a\x00\x93"/XFMGR/XFMGR.PRG"\x00\x00\x00'
GPC = "jakebullet70/x16-blitz-compiler"
# A card that has these keeps its own.
XFMGR_SETTINGS = {"XFMGR/XFMGR.CFG"}
DOS_SETTINGS = {"6502DOS.INI", "6502DOS.REG", "STARTUP.CMD"}
DOS_MARK = "sys/ROMSHELL.COM"                   # The ROM of 6502DOS does not start without it.


class Report:
    """What a source did: text names it, count has its files, replaced and kept have paths."""

    def __init__(self, text):
        self.text = text
        self.count = 0
        self.replaced = []
        self.kept = []


class Site:
    """The downloads. say(text) tells the user something, progress(done, total) counts bytes, and
    ask(text) shows a license and returns True for a yes. progress() is called again while GitHub does
    not answer, and can raise an exception to stop. opened gets each zip that is open: close them when
    the image is written. folder keeps the zips."""

    def __init__(self, say, progress, ask, opened, folder=DOWNLOADS):
        self.say = say
        self.progress = progress
        self.ask = ask
        self.opened = opened
        self.folder = folder
        self.counted = 0, 1             # what progress() gets while GitHub does not answer

    def open(self, url):
        request = urllib.request.Request(url, headers={"User-Agent": "sd-tools"})
        return urllib.request.urlopen(request, timeout=TIMEOUT)

    def pieces(self, url, size=None):
        """Yield the bytes at url in pieces of size, or in one piece without it. A thread of its own waits
        for the network. After a stop it ends by itself, and what it reads is dropped."""
        arrived, over = queue.SimpleQueue(), threading.Event()

        def fetch():
            try:
                with self.open(url) as reply:
                    while (data := reply.read(size)) and not over.is_set():
                        arrived.put(data)
                arrived.put(b"")
            except BaseException as error:
                arrived.put(error)

        self.counted = 0, 1
        threading.Thread(target=fetch, daemon=True).start()
        try:
            while True:
                try:
                    data = arrived.get(timeout=STOP_CHECK)
                except queue.Empty:
                    self.progress(*self.counted)
                    continue
                if isinstance(data, BaseException):
                    raise data
                if not data:
                    return
                yield data
        finally:
            over.set()

    def get(self, url):
        return b"".join(self.pieces(url))

    def download(self, url, name, size, digest=None):
        """Save the zip at url as name. digest is its SHA-256 when GitHub gives one."""
        os.makedirs(self.folder, exist_ok=True)
        path = os.path.join(self.folder, name)
        new = f"{path}.{os.getpid()}.new"       # Two sd-tools can download at the same time.
        done, total = 0, hashlib.sha256()
        self.say(f"Downloading {name}, {size / 1_000_000:,.1f} MB")
        try:
            with open(new, "wb") as file:
                for data in self.pieces(url, 1 << 18):
                    file.write(data)
                    total.update(data)
                    done += len(data)
                    self.counted = done, max(size, done)
                    self.progress(*self.counted)
            if digest and total.hexdigest() != digest or not zipfile.is_zipfile(new):
                raise ImageError(f"{name} did not arrive whole. Try again.")
            try:
                os.replace(new, path)
            except PermissionError:             # The other one has the same download open.
                if not digest or not same_file(path, size, digest):
                    raise
        finally:
            if os.path.exists(new):
                os.remove(new)
        return path

    def release(self, repository, endings):
        """Return the paths of the files in the newest release of repository whose names end in endings,
        and the release's tag."""
        note = os.path.join(self.folder, repository.replace("/", "-") + ".json")
        try:
            newest = json.loads(self.get(f"{API}{repository}/releases/latest"))
            wanted = []
            for ending in endings:
                assets = [a for a in newest["assets"] if a["name"].lower().endswith(ending)]
                if len(assets) != 1:
                    raise ImageError(f"The newest release of {repository} has {len(assets)} files that end "
                                     f"in {ending}")
                name = os.path.basename(assets[0]["name"])
                digest = (assets[0].get("digest") or "").partition("sha256:")[2]
                path = os.path.join(self.folder, name)
                if not same_file(path, assets[0]["size"], digest):
                    self.download(assets[0]["browser_download_url"], name, assets[0]["size"], digest)
                wanted.append(name)
            os.makedirs(self.folder, exist_ok=True)
            with open(note, "w", encoding="utf-8") as file:
                json.dump({"tag": newest["tag_name"], "names": wanted}, file)
            tag = newest["tag_name"]
        except NO_NETWORK as error:
            try:
                with open(note, encoding="utf-8") as file:
                    old = json.load(file)
            except (OSError, ValueError):
                old = {"names": [""]}
            wanted, tag = old["names"], old.get("tag")
            if not all(name and os.path.isfile(os.path.join(self.folder, name)) for name in wanted):
                raise ImageError(f"{repository} cannot be downloaded: {reason(error)}") from None
            self.say(f"{no_answer(error)} {tag} of {repository} from an earlier download is used.")
        return [os.path.join(self.folder, name) for name in wanted], tag

    def standard_card(self):
        """Return the path of the standard card's zip, or None when the user says no to its license."""
        path = os.path.join(self.folder, CARD_ZIP)
        there = None
        if os.path.isfile(path):
            try:
                with zipfile.ZipFile(path) as archive:
                    there = archive.comment.decode("ascii", "replace")
            except (OSError, zipfile.BadZipFile):
                pass
        try:
            if there and json.loads(self.get(f"{API}{CARD}/commits/main"))["sha"] == there:
                return path
            if not self.ask(self.get(CARD_LICENSE_URL).decode("utf-8", "replace")):
                return None
            return self.download(CARD_URL, CARD_ZIP, CARD_BYTES)
        except NO_NETWORK as error:
            if not there:
                raise ImageError(f"The standard card cannot be downloaded: {reason(error)}") from None
            self.say(f"{no_answer(error)} The standard card from an earlier download is used.")
            return path


NO_NETWORK = (urllib.error.URLError, http.client.HTTPException, TimeoutError, ConnectionError,
              json.JSONDecodeError, KeyError)


def reason(error):
    if isinstance(error, urllib.error.HTTPError):
        return f"GitHub answers {error.code}"
    return str(getattr(error, "reason", "") or error or type(error).__name__)


def no_answer(error):
    """Return the sentence that says why an earlier download is used."""
    return f"{reason(error)}." if isinstance(error, urllib.error.HTTPError) else "GitHub cannot be reached."


def same_file(path, size, digest):
    if not os.path.isfile(path) or os.path.getsize(path) != size:
        return False
    if not digest:
        return True
    with open(path, "rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest() == digest if hasattr(
            hashlib, "file_digest") else hashlib.sha256(file.read()).hexdigest() == digest


# From a source to the tree

def add(root, report, where, entry, keep=False):
    """Put entry in the folder where and note it in report. With keep, a file that is there stays."""
    path = f"{where}/{entry.name}" if where else entry.name
    if keep and image.find(root, path) is not None:
        report.kept.append(path)
        return
    if image.put(root, where, entry):
        report.replaced.append(path)
    if not entry.is_folder:
        report.count += 1


def zip_files(path, opened):
    """Yield (name, entry) for the files in a zip. The name has no folder that starts with a dot. opened
    gets the zip, which stays open until the entries are read."""
    try:
        archive = zipfile.ZipFile(path)
    except zipfile.BadZipFile:
        raise ImageError(f"{path} is damaged. Delete it and try again.") from None
    opened.append(archive)
    for info in archive.infolist():
        # XFMGR2's zip has \ in its names. Python turns it into / on Windows only.
        name = info.filename.replace("\\", "/")
        if info.is_dir() or name.endswith("/") or any(p.startswith(".") for p in name.split("/")):
            continue

        def read(info=info):
            try:
                with archive.open(info) as file:
                    while data := file.read(image.CHUNK):
                        yield data
            except (zipfile.BadZipFile, EOFError):
                raise ImageError(f"{path} is damaged. Delete it and try again.") from None

        try:
            when = datetime.datetime(*info.date_time)
        except ValueError:
            when = datetime.datetime(1980, 1, 1)
        yield name, image.Entry(name.rsplit("/", 1)[-1], image.dos_times(when), size=info.file_size,
                                read=read)


def folder_of(path):
    return path.rpartition("/")[0]


def standard_card(root, site):
    path = site.standard_card()
    if path is None:
        raise ImageError("The standard card's license got no yes. No image is made.")
    report = Report("The X16's standard card")
    for name, entry in zip_files(path, site.opened):
        # A name is TOP/sdcard_root/NAME. TOP has the branch in it.
        parts = name.split("/", 2)
        if len(parts) == 3 and parts[1] == "sdcard_root":
            add(root, report, folder_of(parts[2]), entry)
    return checked(report, path)


def xfmgr(root, site):
    (path,), tag = site.release(XFMGR, (".zip",))
    report = Report(f"XFMGR2, {tag}")
    program = None
    for name, entry in zip_files(path, site.opened):
        folder, _, name = name.rpartition("/")
        if folder.upper() == "INST-XFMGR" and name.upper() not in XFMGR_SKIP:
            add(root, report, "XFMGR", entry, f"XFMGR/{name.upper()}" in XFMGR_SETTINGS)
            if name.upper() == "XFMGR.PRG":
                program = entry
    if program is None:
        raise ImageError(f"{path} has no XFMGR.PRG")
    add(root, report, "", image.Entry("XT", program.times, size=len(XT), read=lambda: (XT,)))
    return report


def gpc(root, site):
    (path,), tag = site.release(GPC, (".zip",))
    report = Report(f"The GPC compiler, {tag}")
    for name, entry in zip_files(path, site.opened):
        if name.startswith("GPC/"):
            add(root, report, folder_of(name), entry)
    return checked(report, path)


def veranda(root, site):
    paths, tag = site.release(VERANDA, VERANDA_ZIPS)
    report = Report(f"Veranda, {tag}")
    for path in paths:
        for name, entry in zip_files(path, site.opened):
            top = name.partition("/")[0]        # The zips' folder PC has programs for a PC.
            if top in ("VERANDA", "DOCUMENTS"):
                add(root, report, folder_of(name), entry, top == "DOCUMENTS")
    if image.find(root, "VERANDA/VERANDA.PRG") is None:
        raise ImageError(f"{paths[0]} has no VERANDA/VERANDA.PRG")
    return report


def checked(report, path):
    if not report.count:
        raise ImageError(f"{path} does not have the files that sd-tools looks for")
    return report


def beside(name):
    """Return the path of a part that comes with sd-tools."""
    path = os.path.join(FILES, name)
    if not os.path.exists(path):
        raise ImageError(f"{path} is missing. Unpack the whole zip of sd-tools.")
    return path


def test_programs(root, for_dos):
    """Add the test programs for 6502DOS or for the X16's ROM. Neither system runs the ones of the other."""
    report = Report("The test programs")
    folder = beside("6502DOS-X16BM" if for_dos else "X16BM")
    for name in sorted(os.listdir(folder)):
        add(root, report, "X16BM", image.file_entry(name, os.path.join(folder, name)))
    return report


def is_dos(root):
    """Return True when the tree is a card of 6502DOS."""
    return image.find(root, DOS_MARK) is not None


def dos(root, opened):
    """Add the files of 6502DOS. opened gets the image they are in, which stays open until they are
    written."""
    source = image.Image(beside("6502DOS.IMG"))
    opened.append(source)
    report = Report("6502DOS")
    for path, entry in list(image.files(source.root)):
        if entry.is_folder:
            copy = image.Entry(entry.name, entry.times, {}, attr=entry.attr)
            copy.short, copy.long, copy.mark = entry.short, entry.long, entry.mark
            entry = copy
        add(root, report, folder_of(path), entry, path.upper() in DOS_SETTINGS)
    return report


def own_files(root, folder, not_these=()):
    """Add what is in the user's folder. Names that start with a dot stay out, and the paths
    not_these."""
    report = Report(f"Your files from {folder}")
    if not os.path.isdir(folder):
        raise ImageError(f"{folder} is not a folder")
    skip = {os.path.normcase(os.path.realpath(path)) for path in not_these}

    def walk(real, where, above):
        try:
            names = sorted(os.listdir(real), key=image.key)
        except OSError as error:
            raise ImageError(f"{real} cannot be read: {error.strerror}") from None
        for name in names:
            path = os.path.join(real, name)
            true = os.path.normcase(os.path.realpath(path))
            if name.startswith(".") or true in skip:
                continue
            if os.path.isdir(path):
                if true in above:               # a link to a folder around it
                    continue
                times = image.dos_times(datetime.datetime.fromtimestamp(max(os.path.getmtime(path), 0)))
                add(root, report, where, image.Entry(name, times, {}))
                walk(path, f"{where}/{name}" if where else name, above | {true})
            elif os.path.isfile(path):
                add(root, report, where, image.file_entry(name, path))

    walk(folder, "", {os.path.normcase(os.path.realpath(folder))})
    return report
