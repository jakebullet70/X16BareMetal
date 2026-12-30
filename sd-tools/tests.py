"""Test sd-tools with images that x16emu runs.

    python sd-tools/tests.py [-exe SDTOOLS.EXE] [NAME ...]

NAME is a test, such as gpc or size-64, or the start of some, such as size. Without a name all tests
run, some at the same time. The images are in build/sdtest/. They go away when every test passes. Exit
status 1 when a test fails.

With -exe the tests that run sdtools.py run that exe, which has the folders files/ and downloads/ beside it.

The tests xfmgr and veranda leave a picture of the screen in build/sdpics/, for someone to look at.

x16emu writes to the image it opens, so no test gives it an image of the user. A test stops its own
x16emu by its handle.

The tests use x16emu R49 in C:\\8bitProgramming\\x16emu, its ROM as build/rom/X16.ROM, payload/, 7-Zip and
sd-tools/files/, which mkfiles.py makes. Some download from GitHub. The test full needs the standard
card in sd-tools/downloads/, for which sdtools.py -card asks about the license. build/X16.IMG and
build/VERANDA.IMG are tested when they are there.
"""

import concurrent.futures
import datetime
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import threading
import time
import tkinter
import urllib.error
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, "tools")]

import cards                            # noqa: E402
import image                            # noqa: E402
import mksd                             # noqa: E402
import sources                          # noqa: E402
import window                           # noqa: E402

EMU = r"C:\8bitProgramming\x16emu\x16emu.exe"
SEVEN_ZIP = r"C:\Program Files\7-Zip\7z.exe"
X16_ROM = os.path.join(ROOT, "build", "rom", "X16.ROM")
DOS_ROM = os.path.join(ROOT, "payload", "6502DOS.ROM")
DOS_IMAGE = os.path.join(ROOT, "payload", "6502DOS.IMG")
WORK = os.path.join(ROOT, "build", "sdtest")
PICTURES = os.path.join(ROOT, "build", "sdpics")
WHEN = datetime.datetime(2026, 12, 24, 12, 34, 56)
WORKERS = 6
END = "ENDED"
SAY_END = 'PRINT "END"+"ED"\n'          # It prints END, and its echo does not.
CHKDSK = "CHKDSK C:\nPRINT ERRORLEVEL\n"
FILM = "POKE$9FB5,2\n"                  # x16emu starts its recording, with filming().


class Failed(Exception):
    pass


def check(ok, text):
    if not ok:
        raise Failed(text)


def work(name):
    return os.path.join(WORK, name)


def run(rom, path, keys, limit=60, end=END, rest=0.3, extra=()):
    """Start rom with the image path, type keys and return what it prints up to end and rest seconds
    after it."""
    typed = path + ".keys.txt"
    with open(typed, "w", encoding="latin-1", newline="") as file:
        file.write(keys.replace("\n", "\r"))
    command = [EMU, "-rom", rom, "-sdcard", path, "-nohostfs", "-bas", typed, "-echo", "raw", "-warp",
               "-sound", "none", *extra]
    emu = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=WORK,
                           env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
    printed = bytearray()

    def reader():
        while piece := emu.stdout.read1(4096):
            printed.extend(piece)

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()
    stop = time.time() + limit
    try:
        while time.time() < stop and emu.poll() is None:
            if end.encode() in printed:
                time.sleep(rest)
                break
            time.sleep(0.02)
        alone = emu.poll() is not None
    finally:
        emu.kill()
        emu.wait()
        thread.join()
    text = printed.decode("latin-1").replace("\r", "\n")
    with open(path + ".printed.txt", "w", encoding="utf-8") as file:
        file.write(text)
    check(end in text, f"{os.path.basename(path)}: "
          + (f"x16emu stopped: {text[-200:]!r}" if alone else f"not at its end after {limit} s"))
    return text


def lines(text):
    return [line.strip() for line in text.split("\n")]


def no_error(printed, name):
    """Check that the lines of CHKDSK in printed end with the errorlevel 0."""
    told = [line for line in printed if line]
    asked = [n for n, line in enumerate(told) if line.endswith(">PRINT ERRORLEVEL")]
    check(asked and told[asked[0] + 1] == "0", f"{name}: CHKDSK gives {told[-12:]}")


def seven_zip(path):
    """Return the files 7-Zip finds in the image, as {path: size}, after its test of all of them."""
    def call(*args, **more):
        done = subprocess.run([SEVEN_ZIP, *args], capture_output=True, text=True, encoding="utf-8",
                              errors="replace", **more)
        check(done.returncode == 0, f"{path}: 7-Zip says {done.stdout[-300:]} {done.stderr[-300:]}")
        return done.stdout

    check("Everything is Ok" in call("t", path, "-sccUTF-8"), f"{path}: 7-Zip's test")
    found, name = {}, None
    is_folder = False
    for line in call("l", "-slt", "-sccUTF-8", path).split("----------\n")[-1].splitlines():
        if line.startswith("Path = "):
            name, is_folder = line[7:].replace("\\", "/"), False
        elif line.startswith("Folder = "):
            is_folder = line.endswith("+")
            if not is_folder:
                found[name] = None
        elif line.startswith("Size = ") and line[7:]:
            found[name] = int(line[7:])
        elif line.startswith("Attributes = ") and "D" in line[13:]:
            found.pop(name, None)
    return found


def after_writing(root, path, added):
    """Check that the image still has every file of the tree root the same, and added too.

    root is the tree that image.write() was given. added is {path: bytes}.
    """
    with image.Image(path) as made:
        got = dict(image.files(made.root))
        for name, old in image.files(root):
            new = got.pop(name, None)
            check(new is not None, f"{path}: {name} is gone")
            if not old.is_folder:
                digest = image.hashlib.sha256()
                for piece in new.read():
                    digest.update(piece)
                check(digest.digest() == old.digest, f"{path}: {name} is not the same")
        for name, data in added.items():
            new = got.pop(name, None)
            check(new is not None, f"{path}: {name} is not there")
            if data is not None:
                there = b"".join(new.read())
                check(there == data, f"{path}: {name} holds {there[:80]!r}")
        check(not got, f"{path}: {sorted(got)[:5]} are new")


def make(root, name, megabytes, label):
    path = work(name)
    image.write(root, path, megabytes, label)
    wrong = image.compare(root, path, label)
    check(not wrong, f"{name}: {wrong[:5]}")
    return path


# Step 1: images in and out, sizes, names

def in_and_out(source):
    """An image goes through image.py. mksd.read() reads both with other code."""
    def test():
        name = os.path.basename(source)
        with image.Image(source) as old:
            size = image.best_size(old.root)
            path = make(old.root, "same-" + name, size, old.label)
            tree = list(image.files(old.root))
        want, got = mksd.read(source), mksd.read(path)
        check(want == got, f"{name}: mksd.read finds a difference")
        check(len(want) == len(tree), f"{name}: mksd.read finds {len(want)}, image.py {len(tree)}")
        zipped = seven_zip(path)
        sizes = {entry_name: entry.size for entry_name, entry in tree if not entry.is_folder}
        check(zipped == sizes, f"{name}: 7-Zip finds {sorted(set(zipped.items()) ^ set(sizes.items()))[:5]}")
        return f"{len(tree):,} files and folders, now {size} MB with the label {old.label!r}"
    return test


def names():
    """Names that need care: long, 8.3 with lower case, dots, one alias for many, merges, replacing."""
    root = image.new_root()
    texts = {}

    def add(where, name):
        texts[f"{where}/{name}" if where else name] = f"THIS IS {name}\r".encode("latin-1", "replace")
        entry = image.data_entry(name, list(texts.values())[-1], WHEN)
        return image.put(root, where, entry)

    for name in ("PLAIN.TXT", "lower.txt", "Thirteen.char", "exactly13chars", "Twenty six characters 26.x",
                 ".dotfile", "two.dots.txt", "no extension at all", "CON", "aux.txt", "CAF\xc9.TXT",
                 "\u20ac euro.txt", "x" * 255, "LONGNA~1.TXT", "longname one.txt", "longname two.txt",
                 "a+b=[c];,d.txt", "%", "~", "A.B"):
        check(not add("", name), f"{name!r} replaced a file")
    for n in range(120):
        add("Many Of Them", f"The same start {n:03}.dat")
    add("Many of them/Deep/Deeper", "file.txt")
    check(len(root.children) == 21, "the folders of one name are not one")
    texts.pop("lower.txt")
    check(add("", "LOWER.TXT"), "LOWER.TXT did not replace lower.txt")
    texts["Many Of Them/Deep/Deeper/file.txt"] = texts.pop("Many of them/Deep/Deeper/file.txt")
    for where, bad in (("", "a/b"), ("", "a:b"), ("", "end."), ("", "end "), ("", "y" * 256), ("", ""),
                       ("PLAIN.TXT", "x"), ("", "Many Of Them")):
        try:
            image.put(root, where, image.data_entry(bad, b"", WHEN))
        except image.ImageError:
            continue
        raise Failed(f"{where!r} {bad!r} was taken")
    path = make(root, "names.img", 64, "NAMES")
    with image.Image(path) as made:
        got = {name: b"".join(entry.read()) for name, entry in image.files(made.root)
               if not entry.is_folder}
        check(got == texts, "the files are not the same")
        for folder in [made.root] + [e for _, e in image.files(made.root) if e.is_folder]:
            shorts = [entry.short for entry in folder.children.values()]
            check(len(set(shorts)) == len(shorts), "an 8.3 name is there twice")
        check(image.find(made.root, "PLAIN.TXT").times[4:] == image.dos_times(WHEN)[4:], "the date")
        # An image with aliases goes through again, with a name that takes one of them.
        image.put(made.root, "", image.data_entry("LONGNA~2.TXT", b"MINE", WHEN))
        make(made.root, "names2.img", 64, made.label)
    zipped = seven_zip(path)
    check(len(zipped) == len(texts), f"7-Zip finds {len(zipped)} files, not {len(texts)}")
    printed = lines(run(X16_ROM, path, "".join(
        f'OPEN1,8,2,"/{name}":LINPUT#1,A$:PRINTA$:CLOSE1\n' for name in
        ("PLAIN.TXT", "LONGNAME TWO.TXT", "TWO.DOTS.TXT", "MANY OF THEM/THE SAME START 119.DAT", "CON"))
        + SAY_END))
    for text in ("THIS IS PLAIN.TXT", "THIS IS longname two.txt", "THIS IS CON"):
        check(text in printed, f"the X16 does not print {text!r}")
    return f"{len(texts)} names"


def damage():
    """Files that are no image, and damaged ones, give an ImageError and nothing else."""
    good = work("damage.img")
    root = image.new_root()
    image.put(root, "SUB", image.data_entry("A.BIN", bytes(5000), WHEN))
    image.write(root, good, 64, "")
    layout = image.Layout(64)
    with open(good, "rb") as file:
        data = file.read((image.PARTITION_START + layout.data_start + 100) * image.SECTOR)
    fat = (image.PARTITION_START + image.RESERVED) * image.SECTOR
    top = (image.PARTITION_START + layout.data_start) * image.SECTOR

    def broken(offset, new):
        return data[:offset] + new + data[offset + len(new):]

    sub = data.index(b"SUB        ", top)
    file_entry = data.index(b"A       BIN", top)
    cases = {
        "empty": b"", "short": data[:300], "text": b"HELLO\r\n" * 1000, "zeros": bytes(100000),
        "cut": data[:top - 1000], "cut in the data": data[:top + 1500],
        "loop": broken(fat + 5 * 4, image.struct.pack("<I", 4)),
        "free cluster": broken(fat + 4 * 4, bytes(4)),
        "bad cluster": broken(fat + 4 * 4, image.struct.pack("<I", 0x0FFFFFF7)),
        "outside": broken(file_entry + 26, b"\xFF\xFF"),
        "too long": broken(file_entry + 28, image.struct.pack("<I", 9000000)),
        "folder in itself": broken(sub + 26, b"\x02\x00"),
        "no cluster": broken(file_entry + 26, b"\0\0"),
        "16 bits": broken(image.PARTITION_START * 512 + 22, b"\x40\x00"),
    }
    for name, bad in cases.items():
        path = work(f"damage-{name}.img")
        with open(path, "wb") as file:
            file.write(bad)
        try:
            with image.Image(path) as made:
                for _, entry in image.files(made.root):
                    if not entry.is_folder:
                        for _ in entry.read():
                            pass
        except image.ImageError:
            continue
        raise Failed(f"{name}: read without an error")
    return f"{len(cases)} files refused"


def size(megabytes):
    """An image that is almost full. The X16's ROM and 6502DOS both read its first and last files and
    write one more."""
    def test():
        layout = image.Layout(megabytes)
        block = os.urandom(image.CHUNK)
        with image.Image(DOS_IMAGE) as old:
            root = old.root
            image.put(root, "", image.data_entry("FIRST.TXT", b"FIRST FILE\r\n", WHEN))
            used = layout.needs_all(root) + 20
            blocks = int((layout.clusters - used) * layout.cluster_bytes * 0.97) // image.CHUNK
            filler = image.data_entry("FILLER.BIN", b"", WHEN)
            filler.size, filler.read = blocks * image.CHUNK, lambda: (block for _ in range(blocks))
            image.put(root, "", filler)
            image.put(root, "The Last Folder", image.data_entry("The last file.txt", b"LAST FILE\r\n", WHEN))
            name = f"size-{megabytes}.img"
            path = make(root, name, megabytes, "SIZE TEST")
            sizes = {found: entry.size for found, entry in image.files(root) if not entry.is_folder}
            check(seven_zip(path) == sizes, f"{name}: 7-Zip finds other files")
        last = image.find(root, "The Last Folder/The last file.txt").first
        check(last > layout.clusters * 0.9, f"{name}: the last file is at cluster {last}")

        keys = ('OPEN1,8,2,"/FIRST.TXT":LINPUT#1,A$:PRINTA$:CLOSE1\n'
                'OPEN1,8,2,"/THE LAST FOLDER/THE LAST FILE.TXT":LINPUT#1,A$:PRINTA$:CLOSE1\n'
                'OPEN1,8,1,"/FROMX16.TXT":PRINT#1,"WRITTEN BY THE X16":CLOSE1\n'
                'DOS"$"\n' + SAY_END)
        printed = lines(run(X16_ROM, path, keys))
        for text in ("FIRST FILE", "LAST FILE"):
            check(text in printed, f"{name}: the X16's ROM does not print {text}")
        added = {"FROMX16.TXT": b"WRITTEN BY THE X16\r"}
        after_writing(root, path, added)

        keys = ('CD "\\The Last Folder"\nTYPE "The last file.txt"\nTYPE C:\\FIRST.TXT\n'
                'COPY C:\\FIRST.TXT C:\\FROMDOS.TXT\n' + CHKDSK + SAY_END)
        printed = lines(run(DOS_ROM, path, keys))
        for text in ("FIRST FILE", "LAST FILE"):
            check(text in printed, f"{name}: 6502DOS does not print {text}")
        no_error(printed, name)
        added["FROMDOS.TXT"] = b"FIRST FILE\r\n"
        after_writing(root, path, added)
        return f"{layout.cluster_bytes:,} bytes a cluster, {layout.clusters:,} clusters"
    return test


# Steps 2 and 3: the cards that sdtools.py makes

def command(*switches, status=0, answer=""):
    """Run sdtools.py as a user does and return what it prints. status is the exit status it must have."""
    done = subprocess.run([*program, *map(str, switches)], input=answer, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace",
                          env=dict(os.environ, PYTHONUTF8="1"))
    check(done.returncode == status, f"{switches} gives {done.returncode}: {done.stdout[-600:]}")
    return done.stdout


def save(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as file:
        file.write(data)


def digest_of(pieces):
    digest = image.hashlib.sha256()
    for piece in pieces:
        digest.update(piece)
    return digest.digest()


def file_digest(path):
    return digest_of(image.file_entry("X", path).read())


def tree_of(path):
    """Return {path: SHA-256, or None for a folder} for an image."""
    with image.Image(path) as made:
        return {name: None if entry.is_folder else digest_of(entry.read())
                for name, entry in image.files(made.root)}


def same_tree(got, want, name):
    wrong = sorted(set(got.items()) ^ set(want.items()), key=str)
    check(not wrong, f"{name}: not the same: {[path for path, _ in wrong[:6]]}")


LONG = "My Long Folder/A file with a long name.txt"
# A program that GPC compiles needs the END.
HELLO = '10 FOR I=1 TO 3\n20 PRINT "FROM GPC";I*7\n30 NEXT\n40 END\n'
making = threading.Lock()
program = [sys.executable, "-B", os.path.join(HERE, "sdtools.py")]     # main() changes it for -exe.


def my_folder():
    """Make the folder of a user on the PC and return its path."""
    folder = work("mine")
    save(work("bas/HELLO.BAS"), HELLO.encode())
    save(os.path.join(folder, "GPCTEST", "GPC.INPUT"), b"HELLO.PRG\r\nC.HELLO.PRG\r\n\r\n\r\n")
    subprocess.run([sys.executable, "-B", os.path.join(ROOT, "tools", "mkbas.py"), X16_ROM, work("bas"),
                    os.path.join(folder, "GPCTEST")], check=True, stdout=subprocess.DEVNULL)
    save(os.path.join(folder, *LONG.split("/")), b"MY LONG FILE\r\n")
    save(os.path.join(folder, "lower.txt"), b"MY LOWER FILE\r\n")
    save(os.path.join(folder, "empty.dat"), b"")
    save(os.path.join(folder, ".git", "config"), b"NOT FOR THE CARD")
    os.makedirs(os.path.join(folder, "Empty Folder"), exist_ok=True)
    os.utime(os.path.join(folder, "lower.txt"), (WHEN.timestamp(),) * 2)
    return folder


def tools_card(name):
    """Return the path of a copy of the card with Veranda, XFMGR2, GPC, the test programs and the user's
    folder. The first test that asks for it makes it."""
    card = work("tools.img")
    with making:
        if not os.path.exists(card):
            told = command(card, "-veranda", "-xfmgr", "-gpc", "-tests", "-files", my_folder())
            check("64 MB, all read back the same" in told, told)
    shutil.copyfile(card, work(name))
    return work(name)


def own():
    """The files of a folder on the PC."""
    path = tools_card("own.img")
    # A line of BASIC holds 80 characters.
    printed = lines(run(X16_ROM, path, 'F$="/{}/"\nOPEN1,8,2,F$+"{}":LINPUT#1,A$:PRINTA$:CLOSE1\n'.format(
                        *LONG.upper().split("/"))
                        + 'OPEN1,8,2,"/LOWER.TXT":LINPUT#1,A$:PRINTA$:CLOSE1\nDOS"$"\n' + SAY_END))
    for text in ("MY LONG FILE", "MY LOWER FILE"):
        check(text in printed, f"the X16 does not print {text}")
    check(any('"X16 CARD ' in line for line in printed), "the X16 does not print the label")
    with image.Image(path) as made:
        check(image.find(made.root, ".git") is None, ".git is on the card")
        check(image.find(made.root, "Empty Folder").is_folder, "Empty Folder")
        check(image.find(made.root, "empty.dat").size == 0, "empty.dat")
        check(image.find(made.root, "lower.txt").times[4:] == image.dos_times(WHEN)[4:], "the date")
    # The image is in the user's folder. It does not go in itself, and neither does the one before it.
    folder = work("both")
    save(os.path.join(folder, "a.txt"), b"A")
    card = os.path.join(folder, "CARD.IMG")
    for _ in range(3):
        command(card, "-files", folder, "-label", "my card")
    same_tree(tree_of(card), {"a.txt": digest_of([b"A"])}, "the card in the folder")
    check(sorted(os.listdir(folder)) == ["CARD.IMG", "CARD.IMG.bak", "a.txt"], str(os.listdir(folder)))
    with image.Image(card) as made:
        check(made.label == "MY CARD", f"the label is {made.label!r}")
    return "long names, dates, folders, an image in its own folder"


def gpc():
    """GPC compiles a program on the card. The program runs, and every other file is as it was."""
    path = tools_card("gpc.img")
    printed = lines(run(X16_ROM, path, 'DOS"CD:/GPCTEST"\nLOAD"/GPC/GPC.BIN",8\nRUN\n'
                        'LOAD"C.HELLO.PRG"\nRUN\n' + SAY_END))
    results = [line for line in printed if line.startswith("FROM GPC")]
    check([line.split()[2].strip("\x1d") for line in results] == ["7", "14", "21"], f"it prints {results}")
    before, after = tree_of(work("tools.img")), tree_of(path)
    check(after.pop("GPCTEST/C.HELLO.PRG", None), "C.HELLO.PRG is not on the card")
    same_tree(after, before, "the card after GPC")
    return "compiled and run"


def programs():
    """The programs in /X16BM."""
    path = tools_card("programs.img")
    there = {name[6:-4] for name in tree_of(path) if name.startswith("X16BM/")}
    want = {name[:-4] for name in os.listdir(os.path.join(ROOT, "samples")) if name.endswith(".BAS")}
    check(there == want, f"/X16BM has {sorted(there)}")
    run(X16_ROM, path, 'LOAD"/X16BM/KEYS.PRG"\nRUN\n', 20, "KEY TEST: ESC ENDS")
    return f"{len(there)} programs"


def last_picture(path):
    """Return (width, height, RGB bytes) of the last whole frame of a GIF from x16emu. Its end is cut."""
    with open(path, "rb") as file:
        data = file.read()
    width, height, flags = struct.unpack("<HHB", data[6:11])
    at, colors, clear = 13, None, None
    if flags & 0x80:
        size = 3 << ((flags & 7) + 1)
        colors, at = data[at:at + size], at + size
    screen = bytearray(3 * width * height)

    def blocks(at):
        parts = []
        while data[at]:
            parts.append(data[at + 1:at + 1 + data[at]])
            at += data[at] + 1
        return b"".join(parts), at + 1

    try:
        while data[at] != 0x3B:
            if data[at] == 0x21:
                body, end = blocks(at + 2)
                if data[at + 1] == 0xF9:
                    clear = body[3] if body[0] & 1 else None
                at = end
                continue
            left, top, w, h, flags = struct.unpack("<HHHHB", data[at + 1:at + 10])
            at += 10
            palette = colors
            if flags & 0x80:
                size = 3 << ((flags & 7) + 1)
                palette, at = data[at:at + size], at + size
            bits = data[at]
            body, at = blocks(at + 1)
            pixels = unpack(body, bits)
            for y in range(h):
                row = pixels[y * w:(y + 1) * w]
                if clear is not None and row.count(clear) == len(row):
                    continue
                to = 3 * ((top + y) * width + left)
                for x, c in enumerate(row):
                    if c != clear:
                        screen[to + 3 * x:to + 3 * x + 3] = palette[3 * c:3 * c + 3]
    except (IndexError, struct.error):
        pass
    return width, height, bytes(screen)


def unpack(body, bits):
    """Return the pixels of one frame of a GIF, a byte each."""
    start, stop = 1 << bits, (1 << bits) + 1
    first = [bytes((n,)) for n in range(start)] + [b"", b""]
    out, table, wide, old = [], list(first), bits + 1, None
    store = have = 0
    for byte in body:
        store |= byte << have
        have += 8
        while have >= wide:
            code = store & ((1 << wide) - 1)
            store >>= wide
            have -= wide
            if code == start:
                table, wide, old = list(first), bits + 1, None
                continue
            if code == stop:
                return b"".join(out)
            if old is None:
                new = table[code]
            else:
                new = table[code] if code < len(table) else old + old[:1]
                if len(table) < 4096:
                    table.append(old + new[:1])
            out.append(new)
            old = new
            if len(table) == 1 << wide and wide < 12:
                wide += 1
    return b"".join(out)


def write_png(path, width, height, rgb):
    def part(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    rows = b"".join(b"\0" + rgb[3 * width * y:3 * width * (y + 1)] for y in range(height))
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                   + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b""))


def picture(name):
    """Make PICTURES/NAME.png of the last picture in NAME.gif, for someone to look at."""
    width, height, screen = last_picture(work(name + ".gif"))
    colors = len({screen[at:at + 3] for at in range(0, len(screen), 3)})
    check(colors > 2, f"{name}: the picture has {colors} colors")
    os.makedirs(PICTURES, exist_ok=True)
    path = os.path.join(PICTURES, name + ".png")
    write_png(path, width, height, screen)
    return f"look at {os.path.relpath(path, ROOT)}"


def filming(name):
    return "-gif", work(name + ".gif") + ",wait"


def xfmgr():
    """XFMGR2 starts from /XT and lists the folders."""
    path = tools_card("xfmgr.img")
    text = run(X16_ROM, path, FILM + 'LOAD"/XT"\nRUN\n', 30, "BUILD ", 4, filming("xfmgr"))
    check("X16BM" in text.split("BUILD ")[1], "its list has no X16BM")
    return picture("xfmgr")


def veranda():
    """Veranda moves its files into their folders at its first start and shows its desktop."""
    path = tools_card("veranda.img")
    text = run(X16_ROM, path, 'DOS"CD:VERANDA"\n' + FILM + "BOOT\n", 60, "SHELL STARTED", 6,
               filming("veranda"))
    check(", 0 failed" in text, "its setup failed")
    return picture("veranda")


def from_image():
    """A card that is there gets more files. It keeps its settings, its size and its label."""
    mine = {"XFMGR/XFMGR.CFG": b"MY KEYS", "DOCUMENTS/Game Kit/level.map": b"MY LEVEL",
            "VERANDA/.SYSTEM/DESK": b"MY DESK", "readme.txt": b"OLD", "Games/one.prg": b"ONE"}
    with image.Image(tools_card("from.img")) as old:
        for name, data in mine.items():
            folder, _, name = name.rpartition("/")
            image.put(old.root, folder, image.data_entry(name, data, WHEN))
        card = make(old.root, "mycard.img", 256, "MY LABEL")
    before, want = file_digest(card), tree_of(card)
    folder = work("more")
    save(os.path.join(folder, "README.TXT"), b"NEW")
    save(os.path.join(folder, "GAMES", "two.prg"), b"TWO")
    told = command(card, "-from", card, "-veranda", "-xfmgr", "-gpc", "-files", folder)
    for text in ("Kept the card's own: XFMGR/XFMGR.CFG", "Replaced: README.TXT", "Replaced: XT",
                 "Kept the card's own: DOCUMENTS/Game Kit/level.map", "256 MB, all read back the same"):
        check(text in told, f"it does not say {text!r}")
    check("Replaced: XFMGR/XFMGR.CFG" not in told, "it replaced XFMGR.CFG")
    del want["readme.txt"]
    want["README.TXT"], want["Games/two.prg"] = digest_of([b"NEW"]), digest_of([b"TWO"])
    same_tree(tree_of(card), want, "the card with more files")
    check(file_digest(card + ".bak") == before, "the .bak is not the card before")
    with image.Image(card) as made:
        check(made.label == "MY LABEL", f"the label is {made.label!r}")
    return "settings, size, label and .bak"


def refused():
    """What cannot be done gives a reason and exit status 1. The image that was there stays."""
    folder = work("refused")
    card, x16, dos_card = (os.path.join(folder, name) for name in ("CARD.IMG", "X16.IMG", "DOS.IMG"))
    big, clash = os.path.join(folder, "big"), os.path.join(folder, "clash")
    save(os.path.join(big, "BIG.BIN"), bytes(70 * image.MEGABYTE))
    save(os.path.join(clash, "X16BM"), b"A FILE")
    save(os.path.join(folder, "text.img"), b"NO IMAGE" * 1000)
    save(card, b"THE IMAGE BEFORE")
    shutil.copyfile(DOS_IMAGE, dos_card)
    root = image.new_root()
    image.put(root, "", image.data_entry("A.TXT", b"A", WHEN))
    image.write(root, x16, 64, "X16")
    cases = (
        ("image of their own", "-6502dos", "-xfmgr"),
        ("image of their own", "-6502dos", "-files", big, "-tests", "-gpc"),
        ("is a card of 6502DOS", "-from", dos_card, "-xfmgr"),
        ("is not a card of 6502DOS", "-from", x16, "-6502dos"),
        ("256 MB is enough", "-files", big, "-size", 64),
        ("up to 11 letters", "-label", "TWELVE CHARS"),
        ("up to 11 letters", "-label", "A/B"),
        ("is not a folder", "-files", os.path.join(folder, "nowhere")),
        ("is not a folder", "-files", card),
        ("X16BM", "-tests", "-files", clash),
        ("sdtools: ", "-from", os.path.join(folder, "text.img"), "-tests"),
        ("sdtools: ", "-from", os.path.join(folder, "nowhere.img"), "-tests"),
        ("sdtools: ", "-from", folder, "-tests"),
    )
    # They run side by side, so each has a card of its own.
    cards = [os.path.join(folder, f"CARD{n}.IMG") for n in range(len(cases))]
    for path in cards:
        shutil.copyfile(card, path)
    there = sorted(os.listdir(folder))
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        said = list(pool.map(lambda n: command(cards[n], *cases[n][1:], status=1), range(len(cases))))
    for case, text in zip(cases, said):
        check(case[0] in text and "Traceback" not in text, f"{case} says {text[-500:]}")
    for path in cards:
        check(file_digest(path) == file_digest(card), f"{path} is not as it was")
    for text, path in (("is a folder", folder), ("There is no folder", os.path.join(folder, "no", "A.IMG"))):
        check(text in command(path, "-tests", status=1), text)
    check("IMAGE is missing" in command("-tests", status=1), "no image name")
    check("invalid choice" in command(card, "-size", 100, status=2), "a size of 100")
    check(sorted(os.listdir(folder)) == there, f"now there is {sorted(os.listdir(folder))}")
    return f"{len(cases) + 4} refused"


def stopped():
    """The user stops the work at any time. The image that was there stays."""
    path = work("stopped.img")
    save(path, b"THE IMAGE BEFORE")
    job = cards.Job(path)
    job.tests = True
    job.start = work("stopped-from.img")
    root = image.new_root()
    image.put(root, "", image.data_entry("A.BIN", bytes(5 * image.CHUNK), WHEN))
    image.write(root, job.start, 64, "X16")
    seen = []
    for limit in (0.0, 0.3, 0.7, 1.0):
        def progress(done, total):
            seen.append(done / total)
            if done >= limit * total:
                raise cards.Stopped

        try:
            cards.build(job, lambda text: None, progress, lambda text: False)
        except cards.Stopped:
            check(not os.path.exists(path + ".new"), f"at {limit} the new image stays")
            check(os.path.getsize(path) == 16, f"at {limit} the image before is gone")
            continue
        raise Failed(f"at {limit} it goes on")
    check(max(seen) == 1.0, f"the progress ends at {max(seen)}")
    return "at 4 places"


class FakeSite(sources.Site):
    """The downloads with no network. replies is {the end of a URL: bytes or an exception}."""

    def __init__(self, folder):
        super().__init__(lambda text: self.said.append(text), lambda done, total: None, self.answer, [],
                         folder)
        self.said, self.urls, self.asked, self.replies, self.yes = [], [], [], {}, True

    def answer(self, text):
        self.asked.append(text)
        return self.yes

    def open(self, url):
        self.urls.append(url)
        for end, reply in self.replies.items():
            if url.endswith(end):
                if isinstance(reply, BaseException):
                    raise reply
                return io.BytesIO(reply) if isinstance(reply, bytes) else reply
        raise urllib.error.URLError("no network")


class Cut(io.BytesIO):
    """A download that ends with an error."""

    def read(self, *_):
        if self.tell():
            raise ConnectionResetError("cut")
        return super().read(5)


def zip_of(comment=b"", **files):
    held = io.BytesIO()
    with zipfile.ZipFile(held, "w") as archive:
        archive.comment = comment
        for name, data in files.items():
            archive.writestr(name.replace("__", "/"), data)
    return held.getvalue()


def downloads():
    """New releases, the same release again, no network, GitHub's limit, bad downloads, the license."""
    folder = work("downloads")
    site = FakeSite(folder)

    def error(text, call, *arguments):
        try:
            call(*arguments)
        except image.ImageError as wrong:
            check(text in str(wrong), f"{text!r} is not in {wrong}")
            check(not any(name.endswith(".new") for name in os.listdir(folder)), "a .new stays")
            return
        raise Failed(f"no error with {text!r}")

    def release(tag, data, digest=None):
        """Put a release with one zip on the site that is not there."""
        there = data if isinstance(data, bytes) else b""
        site.urls.clear()
        site.replies = {"GPC.ZIP": data, "/latest": json.dumps({"tag_name": tag, "assets": [
            {"name": "GPC.ZIP", "size": len(there), "browser_download_url": "https://x/GPC.ZIP",
             "digest": "sha256:" + (digest or image.hashlib.sha256(there).hexdigest())}]}).encode()}

    os.makedirs(folder)
    error("cannot be downloaded: no network", site.release, "me/gpc", (".zip",))
    error("cannot be downloaded: no network", site.standard_card)

    one, two = zip_of(GPC__A=b"ONE"), zip_of(GPC__A=b"TWO 2")
    release("1", one)
    (path,), tag = site.release("me/gpc", (".zip",))
    check(tag == "1" and file_digest(path) == digest_of([one]), "release 1")
    site.urls.clear()
    site.release("me/gpc", (".zip",))
    check(len(site.urls) == 1, f"release 1 again opens {site.urls}")
    release("2", two)
    check(site.release("me/gpc", (".zip",))[1] == "2" and file_digest(path) == digest_of([two]), "release 2")
    # Without the newest one, the one that is there is used, and the user reads it.
    limit = urllib.error.HTTPError("https://x", 403, "rate limit exceeded", {}, None)
    for reply in (urllib.error.URLError("no network"), limit, TimeoutError(), b"<html>", b"{}"):
        site.said.clear()
        site.replies = {"/latest": reply}
        check(site.release("me/gpc", (".zip",)) == ([path], "2"), f"{reply!r}: another release")
        check(any("2 of me/gpc from an earlier" in text for text in site.said), f"{reply!r}: {site.said}")
    other = FakeSite(work("empty"))
    other.replies = {"/latest": limit}
    error("GitHub answers 403", other.release, "me/gpc", (".zip",))
    # A bad download changes nothing.
    release("3", zip_of(GPC__A=b"THREE"), digest="0" * 64)
    error("did not arrive whole", site.release, "me/gpc", (".zip",))
    release("3", b"NO ZIP AT ALL")
    error("did not arrive whole", site.release, "me/gpc", (".zip",))
    release("3", Cut(b"PK and more"))
    check(site.release("me/gpc", (".zip",)) == ([path], "2"), "a cut download")
    check(file_digest(path) == digest_of([two]), "the zip of release 2 is not as it was")
    site.replies = {"/latest": b'{"tag_name": "4", "assets": []}'}
    error("has 0 files", site.release, "me/gpc", (".zip",))

    # The license: once for each new download, and never a download without a yes.
    first, second = (zip_of(letter * 40, sdcard__sdcard_root__A=b"A") for letter in (b"a", b"b"))
    site.replies = {"/LICENSE": b"THE LICENSE", "main.zip": first, "/main": b'{"sha": "%s"}' % (b"a" * 40)}
    site.yes = False
    site.urls.clear()
    error("license got no yes", sources.standard_card, image.new_root(), site)
    check(site.asked == ["THE LICENSE"] and not any(url.endswith(".zip") for url in site.urls),
          f"with a no it opens {site.urls}")
    site.yes = True
    root = image.new_root()
    check(sources.standard_card(root, site).count == 1 and image.find(root, "A"), "the card's file")
    site.opened.pop().close()
    check(site.standard_card() and len(site.asked) == 2, "it asks for a card that is there")
    site.replies.update({"main.zip": second, "/main": b'{"sha": "%s"}' % (b"b" * 40)})
    check(file_digest(site.standard_card()) == digest_of([second]) and len(site.asked) == 3, "the new card")
    site.replies = {}
    check(site.standard_card() and len(site.asked) == 3, "the card without a network")
    save(os.path.join(folder, sources.CARD_ZIP), second[:len(second) // 2])
    error("cannot be downloaded", site.standard_card)

    # A name in a zip cannot leave the card, and a damaged file in a zip gives an error.
    for name, text in (("GPC/../../evil", "does not have the files"), ("GPC/A:B", "cannot hold")):
        release("5", zip_of(**{name: b"X"}))
        error(text, sources.gpc, image.new_root(), site)
        site.opened.pop().close()
    bad = bytearray(zip_of(GPC__A=b"HELLO HELLO"))
    bad[bad.index(b"HELLO")] ^= 1
    save(work("bad.zip"), bytes(bad))
    (_, entry), = sources.zip_files(work("bad.zip"), site.opened)
    error("is damaged", lambda: b"".join(entry.read()))
    for archive in site.opened:
        archive.close()
    return "releases, no network, bad downloads, the license"


def full():
    """Everything for the X16's ROM, with the standard card. 7-Zip finds each file of the standard card."""
    path = work("full.img")
    told = command(path, "-card", "-veranda", "-xfmgr", "-gpc", "-tests")
    check("512 MB, all read back the same" in told, told)
    found = seven_zip(path)
    with zipfile.ZipFile(os.path.join(sources.DOWNLOADS, sources.CARD_ZIP)) as archive, \
            image.Image(path) as made:
        count = 0
        for info in archive.infolist():
            top, _, name = info.filename.partition("/sdcard_root/")
            if not name or info.is_dir() or name.rpartition("/")[2].startswith("."):
                continue
            check(found.get(name) == info.file_size, f"{name}: 7-Zip finds {found.get(name)} bytes")
            crc = 0
            for piece in image.find(made.root, name).read():
                crc = zlib.crc32(piece, crc)
            check(crc == info.CRC, f"{name}: not the bytes of the zip")
            count += 1
    printed = run(X16_ROM, path, 'DOS"$"\nDOS"CD:/X16BM"\nLOAD"CLOCK.PRG"\n' + SAY_END)
    for name in ('"X16 CARD ', '"GAMES"', '"VERANDA"', '"XFMGR"', '"GPC"', '"X16BM"', '"XT"'):
        check(name in printed, f"the X16 does not list {name}")
    return f"{len(found):,} files, {count:,} of them from the standard card"


def dos():
    """A card of 6502DOS with the user's files. A new 6502DOS on it keeps the settings."""
    folder = work("dosfiles")
    save(os.path.join(folder, *LONG.split("/")), b"MY LONG FILE\r\n")
    save(os.path.join(folder, "MINE.CMD"), b'PRINT "FROM MY BATCH"\r\n')
    path = work("dos.img")
    told = command(path, "-6502dos", "-tests", "-files", folder)
    check("64 MB, all read back the same" in told, told)
    want = tree_of(DOS_IMAGE)
    tests = {"X16BM/PADTEST.COM": file_digest(os.path.join(sources.FILES, "6502DOS-X16BM", "PADTEST.COM"))}
    want.update(tests, X16BM=None)
    for name, data in ((LONG, b"MY LONG FILE\r\n"), ("MINE.CMD", b'PRINT "FROM MY BATCH"\r\n')):
        want[name] = digest_of([data])
    want[LONG.split("/")[0]] = None
    same_tree(tree_of(path), want, "the card of 6502DOS")
    with image.Image(path) as made:
        check(made.label == "6502DOS", f"the label is {made.label!r}")
    shutil.copyfile(path, work("dosrun.img"))
    printed = lines(run(DOS_ROM, work("dosrun.img"), f'TYPE "\\{LONG}"\n'.replace("/", "\\")
                        + "MINE\nNETSTAT\n" + CHKDSK + SAY_END))
    for text in ("MY LONG FILE", "FROM MY BATCH", "No network: no network card"):
        check(text in printed, f"6502DOS does not print {text}")
    no_error(printed, "dosrun.img")
    # A card of 6502DOS that is there gets the test programs too.
    card = work("dostests.img")
    shutil.copyfile(DOS_IMAGE, card)
    command(card, "-from", card, "-tests")
    same_tree(tree_of(card), dict(tree_of(DOS_IMAGE), **tests, X16BM=None), "the card with the test programs")

    mine = {"6502DOS.INI": b"MY INI", "6502DOS.REG": b"MY REG", "startup.cmd": b"REM MINE"}
    with image.Image(path) as old:
        for name, data in mine.items():
            image.put(old.root, "", image.data_entry(name, data, WHEN))
            want[name] = digest_of([data])
        del old.root.children["CMDSHELL.TXT"]
        card = make(old.root, "dosmine.img", 256, "MINE")
    told = command(card, "-from", card, "-6502dos")
    for name in mine:
        check(f"Kept the card's own: {name}" in told, f"it does not say that it kept {name}")
    check("256 MB, all read back the same" in told, told)
    same_tree(tree_of(card), want, "the card with a new 6502DOS")
    return "the user's files, a batch file, the test programs, CHKDSK, settings"



# Step 4: the window

def in_window():
    """The window makes images for both systems, adds to one, stops, asks and says what is missing."""
    errors = []
    window.messagebox.showerror = lambda title, text, parent: errors.append(text)
    root = tkinter.Tk()
    root.geometry("+4000+3000")         # beside the screen
    faults = []
    root.report_callback_exception = lambda kind, value, trace: faults.append(repr(value))

    def until(done, limit=60):
        stop = time.time() + limit
        while not done():
            check(time.time() < stop, f"the window is not done after {limit} s")
            root.update()
            time.sleep(0.01)

    def make():
        errors.clear()
        page.make_button.invoke()
        until(lambda: not page.running)
        return page.log.get("1.0", "end")

    try:
        page = window.Window(root)
        folder = work("window")
        mine = os.path.join(folder, "mine")
        save(os.path.join(mine, "A.TXT"), b"A")
        make()
        check("Pick what goes on" in errors[0], f"with nothing picked: {errors}")

        # A new card for the X16
        page.path.set(os.path.join(folder, "X16.IMG"))
        page.picked["xfmgr"].set(True)
        page.picked["tests"].set(True)
        page.label.set("mine")
        told = make()
        check(not errors and "64 MB, all read back the same" in told, f"{errors} {told}")
        first = tree_of(page.path.get())
        check("XT" in first and "X16BM/KEYS.PRG" in first and "GPC" not in first, "the first card")

        # The user's files on it
        page.is_new.set(False)
        page.adapt()
        make()
        check("Pick the image to start from" in errors[0], f"with no image to start from: {errors}")
        page.start.set(page.path.get())
        page.picked["xfmgr"].set(False)
        page.picked["tests"].set(False)
        page.label.set("")
        page.files.set(mine)
        page.size.set("256 MB")
        told = make()
        check(not errors and "256 MB, all read back the same" in told, f"{errors} {told}")
        first["A.TXT"] = digest_of([b"A"])
        same_tree(tree_of(page.path.get()), first, "the card with the user's files")
        with image.Image(page.path.get()) as made:
            check(made.label == "MINE", f"the label is {made.label!r}")

        # A card of 6502DOS
        page.system.set(window.DOS)
        page.adapt()
        check(os.path.basename(page.path.get()) == "6502DOS.IMG" and not page.dos.get(), "a card that is there")
        page.is_new.set(True)
        page.adapt()
        check(page.dos.get(), "a new card has 6502DOS")
        page.files.set("")
        page.size.set(window.AUTOMATIC)
        told = make()
        check(not errors and "64 MB, all read back the same" in told, f"{errors} {told}")
        same_tree(tree_of(page.path.get()), tree_of(DOS_IMAGE), "the card of 6502DOS")
        page.picked["tests"].set(True)
        told = make()
        check(not errors and "X16BM/PADTEST.COM" in tree_of(page.path.get()), f"PADTEST: {errors} {told}")

        # Stop, and a wrong folder
        before = file_digest(page.path.get())
        page.root.after(150, page.stop)
        page.size.set("2 GB")
        told = make()
        check("Stopped. No image is made." in told and not errors, f"after Stop: {errors} {told}")
        page.files.set(os.path.join(folder, "nowhere"))
        make()
        check("is not a folder" in errors[0], f"with a wrong folder: {errors}")
        check(file_digest(page.path.get()) == before, "the image before is not as it was")
        check(sorted(os.listdir(folder)) == ["6502DOS.IMG", "6502DOS.IMG.bak", "X16.IMG", "X16.IMG.bak", "mine"],
              str(os.listdir(folder)))
        check(str(page.make_button.cget("state")) == "normal", "the button is grey")

        # The license
        for button, answer in (("I accept", True), ("No", False)):
            stop = time.time() + 60

            def press():
                # The license takes the grab when it is on the screen. A press before that ends the run.
                if root.grab_current() is None and time.time() < stop:
                    root.after(50, press)
                    return
                parts = [w for w in root.winfo_children() if isinstance(w, tkinter.Toplevel)]
                for part in parts:      # It grows to all that is in the first one.
                    parts += part.winfo_children()
                next(w for w in parts if w.winfo_class() == "TButton" and w.cget("text") == button).invoke()

            root.after(0, press)
            check(window.License(root, "A LICENSE").yes is answer, f"{button} gives {not answer}")
        check(not faults, f"faults: {faults}")
        return "both systems, the user's files, Stop, errors, the license"
    finally:
        root.destroy()


TESTS = {
    "names": names,
    "damage": damage,
    "same-6502dos": in_and_out(DOS_IMAGE),
    "full": full,
    "own": own,
    "gpc": gpc,
    "programs": programs,
    "xfmgr": xfmgr,
    "veranda": veranda,
    "from": from_image,
    "refused": refused,
    "stopped": stopped,
    "downloads": downloads,
    "6502dos": dos,
    "window": in_window,
}
for image_path in ("X16.IMG", "VERANDA.IMG"):
    image_path = os.path.join(ROOT, "build", image_path)
    if os.path.exists(image_path):
        TESTS["same-" + os.path.basename(image_path)[:-4].lower()] = in_and_out(image_path)
for number in reversed(image.SIZES):
    TESTS[f"size-{number}"] = size(number)


def timed(test):
    start = time.time()
    try:
        text, ok = test(), True
    except (Failed, image.ImageError, OSError) as error:
        text, ok = str(error), False
    return ok, text, time.time() - start


def main():
    arguments = sys.argv[1:]
    if arguments[:1] == ["-exe"] and len(arguments) > 1:
        program[:] = [os.path.abspath(arguments[1])]
        arguments = arguments[2:]
    wanted = [name.lower() for name in arguments] or list(TESTS)
    chosen = [name for name in TESTS if any(name == w or name.startswith(w + "-") for w in wanted)]
    if not chosen:
        sys.exit("The tests: " + ", ".join(TESTS))
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK, exist_ok=True)
    start, failed = time.time(), 0

    def report(name, ok, text, seconds):
        nonlocal failed
        failed += not ok
        print(f"{'ok  ' if ok else 'FAIL'}  {name:<16} {seconds:5.1f} s  "
              + text.encode("ascii", "backslashreplace").decode(), flush=True)

    with concurrent.futures.ThreadPoolExecutor(WORKERS) as pool:
        # tkinter works in the main thread only.
        running = {pool.submit(timed, TESTS[name]): name for name in chosen if name != "window"}
        if "window" in chosen:
            report("window", *timed(in_window))
        for done in concurrent.futures.as_completed(running):
            report(running[done], *done.result())
    print(f"{len(chosen) - failed} of {len(chosen)} passed in {time.time() - start:.1f} s")
    if failed:
        sys.exit(1)
    shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main()
