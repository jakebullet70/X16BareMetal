"""Make the release zip of sd-tools, with SDTOOLS.EXE in it.

    python sd-tools/mkzip.py VERSION

VERSION is part of the zip's name, as in 0.1.0-beta2. The zip is build/release/sd-tools-VERSION.zip and
holds one folder, sd-tools. It never holds the X16's standard card, whose license forbids it, or any
other download.

It runs mkfiles.py and PyInstaller, so it works on Windows only. It names each file of the zip that is
not committed. Test the exe with tests.py -exe.

Change SDTOOLS.TXT too for a new version: it names the version and the Git tag.
"""

import hashlib
import os
import re
import subprocess
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
BUILT = os.path.join(ROOT, "build", "sd-tools")
EXE = os.path.join(BUILT, "SDTOOLS.EXE")
SCRIPTS = ("sdtools.py", "window.py", "cards.py", "sources.py", "image.py")     # for Mac and Linux
CODE = ("sd-tools", "samples", "payload", "tools/mkbas.py", "LICENSE")


def read(path):
    with open(path, "rb") as file:
        return file.read()


def main():
    if len(sys.argv) != 2 or not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(-[a-z0-9]+)?", sys.argv[1]):
        sys.exit("Usage: python sd-tools/mkzip.py VERSION, as in 0.1.0-beta2")
    version = sys.argv[1]
    if f"v{version}.".encode() not in read(os.path.join(HERE, "SDTOOLS.TXT")):
        sys.exit(f"SDTOOLS.TXT does not name the tag v{version}")
    subprocess.run([sys.executable, "-B", os.path.join(HERE, "mkfiles.py")], check=True)
    subprocess.run([sys.executable, "-m", "PyInstaller", "--noconfirm", "--log-level", "WARN",
                    "--distpath", BUILT, "--workpath", os.path.join(BUILT, "work"),
                    os.path.join(HERE, "sdtools.spec")], check=True)

    files = {"SDTOOLS.EXE": EXE, "SDTOOLS.TXT": os.path.join(HERE, "SDTOOLS.TXT"),
             "LICENSE": os.path.join(ROOT, "LICENSE")}
    files.update({name: os.path.join(HERE, name) for name in SCRIPTS})
    for folder, _, names in os.walk(os.path.join(HERE, "files")):
        for name in sorted(names):
            path = os.path.join(folder, name)
            files[os.path.relpath(path, HERE).replace(os.sep, "/")] = path
    python = os.path.dirname(sys.executable)
    files["licenses/Python.txt"] = os.path.join(python, "LICENSE.txt")
    files["licenses/Tcl-Tk.txt"] = os.path.join(python, "tcl", "tk8.6", "license.terms")

    target = os.path.join(ROOT, "build", "release", f"sd-tools-{version}.zip")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    data = {}
    for name, path in files.items():
        data[name] = read(path)
        if name.lower().endswith((".txt", ".py")) or name == "LICENSE":
            data[name] = data[name].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, held in data.items():
            archive.writestr("sd-tools/" + name, held)
    with zipfile.ZipFile(target) as archive:
        if archive.testzip() or len(archive.namelist()) != len(data):
            sys.exit("The zip reads back wrong")
    for name, held in data.items():
        print(f"{len(held):>10,}  {name}")
    whole = read(target)
    print(f"\n{target}\n{len(whole):,} bytes, SHA-256 {hashlib.sha256(whole).hexdigest()}")
    changed = subprocess.run(["git", "status", "--porcelain", "--", *CODE], cwd=ROOT, capture_output=True,
                             text=True, check=True).stdout
    if changed:
        print("\nNot committed, so this zip is not for a release:\n" + changed)


if __name__ == "__main__":
    main()
