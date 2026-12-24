"""Test sd-tools with images that x16emu runs.

    python sd-tools/tests.py [NAME ...]

NAME is a test, such as sizes or 6502dos. Without a name all tests run, some at the same time. The
images are in build/sdtest/. They go away when every test passes. Exit status 1 when a test fails.

x16emu writes to the image it opens, so no test gives it an image of the user. A test stops its own
x16emu by its handle.

The tests use x16emu R49 in C:\\8bitProgramming\\x16emu, its ROM as build/rom/X16.ROM, payload/ and 7-Zip.
build/X16.IMG and build/VERANDA.IMG are tested when they are there.
"""

import concurrent.futures
import datetime
import os
import shutil
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, "tools")]

import image                            # noqa: E402
import mksd                             # noqa: E402

EMU = r"C:\8bitProgramming\x16emu\x16emu.exe"
SEVEN_ZIP = r"C:\Program Files\7-Zip\7z.exe"
X16_ROM = os.path.join(ROOT, "build", "rom", "X16.ROM")
DOS_ROM = os.path.join(ROOT, "payload", "6502DOS.ROM")
DOS_IMAGE = os.path.join(ROOT, "payload", "SD.IMG")
WORK = os.path.join(ROOT, "build", "sdtest")
WHEN = datetime.datetime(2026, 12, 24, 12, 34, 56)
WORKERS = 6
END = "ALL"                             # The typed line PRINT "AL"+"L" prints it, and its echo does not.


class Failed(Exception):
    pass


def check(ok, text):
    if not ok:
        raise Failed(text)


def work(name):
    return os.path.join(WORK, name)


def run(rom, path, keys, limit=60, end=END, extra=()):
    """Start rom with the image path, type keys and return what it prints up to end."""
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
                time.sleep(0.3)
                break
            time.sleep(0.02)
    finally:
        emu.kill()
        emu.wait()
        thread.join()
    text = printed.decode("latin-1").replace("\r", "\n")
    with open(path + ".printed.txt", "w", encoding="utf-8") as file:
        file.write(text)
    check(end in text, f"{os.path.basename(path)}: not at its end after {limit} s")
    return text


def lines(text):
    return [line.strip() for line in text.split("\n")]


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
        + 'PRINT"AL"+"L"\n'))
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
        last = image.find(root, "The Last Folder/The last file.txt").first
        check(last > layout.clusters * 0.9, f"{name}: the last file is at cluster {last}")

        keys = ('OPEN1,8,2,"/FIRST.TXT":LINPUT#1,A$:PRINTA$:CLOSE1\n'
                'OPEN1,8,2,"/THE LAST FOLDER/THE LAST FILE.TXT":LINPUT#1,A$:PRINTA$:CLOSE1\n'
                'OPEN1,8,1,"/FROMX16.TXT":PRINT#1,"WRITTEN BY THE X16":CLOSE1\n'
                'DOS"$"\nPRINT"AL"+"L"\n')
        printed = lines(run(X16_ROM, path, keys))
        for text in ("FIRST FILE", "LAST FILE"):
            check(text in printed, f"{name}: the X16's ROM does not print {text}")
        added = {"FROMX16.TXT": b"WRITTEN BY THE X16\r"}
        after_writing(root, path, added)

        keys = ('CD "\\The Last Folder"\nTYPE "The last file.txt"\nTYPE C:\\FIRST.TXT\n'
                'COPY C:\\FIRST.TXT C:\\FROMDOS.TXT\nCHKDSK C:\nPRINT ERRORLEVEL\n'
                'PRINT "AL"+"L"\n')
        printed = lines(run(DOS_ROM, path, keys))
        for text in ("FIRST FILE", "LAST FILE"):
            check(text in printed, f"{name}: 6502DOS does not print {text}")
        told = [line for line in printed if line]
        asked = [n for n, line in enumerate(told) if line.endswith(">PRINT ERRORLEVEL")]
        check(asked and told[asked[0] + 1] == "0", f"{name}: CHKDSK gives {told[-12:]}")
        added["FROMDOS.TXT"] = b"FIRST FILE\r\n"
        after_writing(root, path, added)
        return f"{layout.cluster_bytes:,} bytes a cluster, {layout.clusters:,} clusters"
    return test


TESTS = {
    "names": names,
    "damage": damage,
    "same-6502dos": in_and_out(DOS_IMAGE),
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
    except (Failed, image.ImageError) as error:
        text, ok = str(error), False
    return ok, text, time.time() - start


def main():
    wanted = [name.lower() for name in sys.argv[1:]] or list(TESTS)
    chosen = [name for name in TESTS if any(name == w or name.startswith(w + "-") for w in wanted)]
    if not chosen:
        sys.exit("The tests: " + ", ".join(TESTS))
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK, exist_ok=True)
    start, failed = time.time(), 0
    with concurrent.futures.ThreadPoolExecutor(WORKERS) as pool:
        running = {pool.submit(timed, TESTS[name]): name for name in chosen}
        for done in concurrent.futures.as_completed(running):
            ok, text, seconds = done.result()
            failed += not ok
            print(f"{'ok  ' if ok else 'FAIL'}  {running[done]:<16} {seconds:5.1f} s  "
                  + text.encode("ascii", "backslashreplace").decode(), flush=True)
    print(f"{len(chosen) - failed} of {len(chosen)} passed in {time.time() - start:.1f} s")
    if failed:
        sys.exit(1)
    shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main()
