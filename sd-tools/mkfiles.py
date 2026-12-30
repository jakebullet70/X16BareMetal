"""Make the folder sd-tools/files, the parts that come with sd-tools.

    python sd-tools/mkfiles.py

    files/6502DOS.IMG            the card of 6502DOS, from payload/
    files/6502DOS-LICENSE.txt, files/6502DOS-NOTICE.txt
    files/X16BM/*.PRG            the BASIC programs of samples/, for the X16's ROM
    files/6502DOS-X16BM/*.COM    the UXCBASIC programs of samples/, for 6502DOS

The BASIC programs need the keywords in the X16's ROM: build/rom/X16.ROM, which is rom.bin of an x16emu
release. The UXCBASIC ones need its compiler, in the folder 6502DOS beside this project. The folder files is
not in Git.
"""

import glob
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FILES = os.path.join(HERE, "files")
X16_ROM = os.path.join(ROOT, "build", "rom", "X16.ROM")
DOS = os.path.join(os.path.dirname(ROOT), "6502DOS")
UXC = os.path.join(DOS, "UXCBASIC", "pyuxc", "pyuxc.py")
PAYLOAD = {"6502DOS.IMG": "6502DOS.IMG", "LICENSE": "6502DOS-LICENSE.txt", "NOTICE": "6502DOS-NOTICE.txt"}


def main():
    if not os.path.isfile(X16_ROM):
        sys.exit(f"Missing: {X16_ROM}, which is rom.bin of an x16emu release")
    if not os.path.isfile(UXC):
        sys.exit(f"Missing: {UXC}, the UXCBASIC compiler of 6502DOS")
    programs = os.path.join(FILES, "X16BM")
    shutil.rmtree(programs, ignore_errors=True)
    os.makedirs(programs)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "mkbas.py"), X16_ROM,
                    os.path.join(ROOT, "samples"), programs], check=True, stdout=subprocess.DEVNULL)
    dos_programs = os.path.join(FILES, "6502DOS-X16BM")
    shutil.rmtree(dos_programs, ignore_errors=True)
    os.makedirs(dos_programs)
    for path in glob.glob(os.path.join(ROOT, "samples", "*.UXB")):
        subprocess.run([sys.executable, "-B", UXC, "-I", os.path.join(DOS, "lib"), "-o", dos_programs, path],
                       check=True, stdout=subprocess.DEVNULL)
        made = os.path.join(dos_programs, os.path.basename(path)[:-4])
        os.rename(made + ".PRG", made + ".COM")
    for name, new in PAYLOAD.items():
        shutil.copyfile(os.path.join(ROOT, "payload", name), os.path.join(FILES, new))
    print(f"{FILES}: {len(os.listdir(programs))} programs for the X16's ROM, {len(os.listdir(dos_programs))} "
          f"for 6502DOS, and {', '.join(PAYLOAD.values())}")


if __name__ == "__main__":
    main()
