"""Make the folder sd-tools/files, the parts that come with sd-tools.

    python sd-tools/mkfiles.py

    files/6502DOS.IMG            the card of 6502DOS, from payload/
    files/6502DOS-LICENSE.txt, files/6502DOS-NOTICE.txt
    files/X16BM/*.PRG            the programs of samples/

The programs need the keywords in the X16's ROM: build/rom/X16.ROM, which is rom.bin of an x16emu
release. The folder is not in Git.
"""

import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FILES = os.path.join(HERE, "files")
X16_ROM = os.path.join(ROOT, "build", "rom", "X16.ROM")
PAYLOAD = {"6502DOS.IMG": "6502DOS.IMG", "LICENSE": "6502DOS-LICENSE.txt", "NOTICE": "6502DOS-NOTICE.txt"}


def main():
    if not os.path.isfile(X16_ROM):
        sys.exit(f"Missing: {X16_ROM}, which is rom.bin of an x16emu release")
    programs = os.path.join(FILES, "X16BM")
    shutil.rmtree(programs, ignore_errors=True)
    os.makedirs(programs)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "mkbas.py"), X16_ROM,
                    os.path.join(ROOT, "samples"), programs], check=True, stdout=subprocess.DEVNULL)
    for name, new in PAYLOAD.items():
        shutil.copyfile(os.path.join(ROOT, "payload", name), os.path.join(FILES, new))
    print(f"{FILES}: {len(os.listdir(programs))} programs and {', '.join(PAYLOAD.values())}")


if __name__ == "__main__":
    main()
