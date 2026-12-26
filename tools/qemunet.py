"""Test the network next to the running X16 in QEMU.

    python tools/qemunet.py build [-upstream FOLDER]
    python tools/qemunet.py test [RUN ...]

build makes the kernel for the test, build/qemunet/kernel/kernel8.img. It is the QEMU=1 TIMING=1 kernel with the
two changes in CHANGES to Circle's USB code. Without them, the frames for the Pi do not arrive over QEMU's
adapter usb-net. The changes are for QEMU only. The files in upstream/ stay as they are. FOLDER is the
project's folder upstream, for a git worktree, which has none.

test starts one QEMU for each RUN, all at the same time, with network=on and 6502DOS from payload/. Without a
RUN it takes all three:

    slow    tools/netload.py -rate 12, for 30 s
    full    tools/netload.py, for 30 s
    flood   short connections one after the other for 15 s, every fourth one cut off, then netload.py -rate 50 for 10 s

A run passes when the Pi gets an address, acknowledges each byte of netload.py, and still writes its status
line at the end. The speeds do not say how fast a Pi is. The logs and QEMU's records of the frames stay in
build/qemunet/test until the next test. Exit status 1 when the build or a run fails.
"""

import argparse
import os
import random
import re
import shutil
import socket
import struct
import subprocess
import sys
import threading
import time

import mksd

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "build", "qemunet")
KERNEL = os.path.join(OUT, "kernel", "kernel8.img")
TEST = os.path.join(OUT, "test")
QEMU = r"C:\Program Files\qemu\qemu-system-aarch64.exe"
BASH = r"C:\8bitProgramming\msys64\usr\bin\bash.exe"
TOOLCHAIN = r"C:\8bitProgramming\arm-gnu-toolchain-15.2.rel1-aarch64-none-elf\bin"

PORT = 6503                         # LOAD_PORT in host/circle/online.cpp
RUNS = ("slow", "full", "flood")
CARD_SIZE = 64 * 1024 * 1024        # QEMU takes a power of 2 only
CARD_CLUSTERS = 66000               # FatFs does not mount fewer as FAT32
JOIN = 35                           # seconds from the start to the address
AFTER = 11                          # seconds after the load, for two status lines

# File in Circle's lib/usb, old text, new text.
CHANGES = (
    # QEMU repeats an empty bulk read by itself, after Circle has ended it.
    ("usbrequest.cpp",
     "\tm_bCompleteOnNAK = TRUE;\n",
     ""),
    # The NAK bit of the empty reads is still set when the data comes.
    ("dwhcixferstagedata.cpp",
     "\tm_nTransactionStatus = nStatus;\n\n\tif (  nStatus\n",
     "\tif (nStatus & DWHCI_HOST_CHAN_INT_XFER_COMPLETE)\n"
     "\t\tnStatus &= ~DWHCI_HOST_CHAN_INT_NAK;\n\n"
     "\tm_nTransactionStatus = nStatus;\n\n\tif (  nStatus\n"),
)

# libusb.a is Circle's, with the changed files in it.
USB_MAKEFILE = """\
CIRCLEHOME = {circle}
OBJS = {objects}
all: libusb.a
include $(CIRCLEHOME)/Rules.mk
CFLAGS += -mstrict-align
libusb.a: $(OBJS)
	cp $(CIRCLEHOME)/lib/usb/libusb.a $@
	$(AR) r $@ $(OBJS)
"""

# Takes the place of circle-stdlib's Config.mk.
CONFIG = """\
include {stdlib}/Config.mk
CIRCLE_STDLIB_CIRCLE_LIBS := $(subst $(CIRCLEHOME)/lib/usb/libusb.a,{usb}/libusb.a,$(CIRCLE_STDLIB_CIRCLE_LIBS))
"""

screen = threading.Lock()


class Failed(Exception):
    pass


def msys(path):
    """Return path as MSYS2 writes it: C:\\dev is /c/dev."""
    drive, rest = os.path.splitdrive(os.path.abspath(path))
    return "/" + drive[0].lower() + rest.replace("\\", "/")


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as file:
        file.write(text)


def read(path):
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8", errors="replace") as file:
        return file.read()


def build(upstream):
    stdlib = os.path.join(upstream, "circle-stdlib-qemu")
    circle = os.path.join(stdlib, "libs", "circle")
    if not os.path.exists(os.path.join(circle, "lib", "usb", "libusb.a")):
        sys.exit(f"qemunet: {stdlib} does not hold the built library")
    usb = os.path.join(OUT, "usb")
    for name, old, new in CHANGES:
        text = read(os.path.join(circle, "lib", "usb", name))
        if text.count(old) != 1:
            sys.exit(f"qemunet: Circle's {name} is not the one that CHANGES fits")
        write(os.path.join(usb, name), text.replace(old, new))
    objects = " ".join(name.replace(".cpp", ".o") for name, _, _ in CHANGES)
    write(os.path.join(usb, "Makefile"), USB_MAKEFILE.format(circle=msys(circle), objects=objects))
    write(os.path.join(OUT, "stdlib", "Config.mk"), CONFIG.format(stdlib=msys(stdlib), usb=msys(usb)))

    commands = (f"export PATH={msys(TOOLCHAIN)}:$PATH && make -C {msys(usb)} && "
                f"make -j8 -C {msys(os.path.join(ROOT, 'host', 'circle'))} QEMU=1 TIMING=1 "
                f"STDLIB={msys(os.path.join(OUT, 'stdlib'))} OUT={msys(os.path.dirname(KERNEL))}")
    start = time.monotonic()
    code = subprocess.run([BASH, "-lc", commands], env=dict(os.environ, MSYSTEM="MINGW64")).returncode
    if code:
        sys.exit(f"qemunet: make ended with {code}")
    print(f"{KERNEL}: {os.path.getsize(KERNEL):,} bytes, in {time.monotonic() - start:.1f} s")


def make_card(image):
    folder = os.path.join(TEST, "card")
    write(os.path.join(folder, "x16bm.txt"), "rom=6502DOS.ROM\ncard=6502DOS.IMG\nnetwork=on\n")
    for name in ("6502DOS.ROM", "6502DOS.IMG"):
        shutil.copy2(os.path.join(ROOT, "payload", name), folder)
    mksd.make(folder, image, clusters=CARD_CLUSTERS)
    with open(image, "r+b") as file:
        file.truncate(CARD_SIZE)


def netload(address, *options):
    """Run tools/netload.py. Return the number of bytes it sent."""
    script = os.path.join(ROOT, "tools", "netload.py")
    done = subprocess.run([sys.executable, "-B", script, address, *options], capture_output=True, text=True)
    if done.returncode:
        raise Failed(done.stderr.strip())
    return int(re.search(r"([\d,]+) bytes in", done.stdout)[1].replace(",", ""))


def flood(address, seconds):
    """Open connections, send up to 20,000 bytes and close. Return the number of connections."""
    pick = random.Random(1)
    end = time.monotonic() + seconds
    count = 0
    while time.monotonic() < end:
        count += 1
        with socket.create_connection((address, PORT), 5) as connection:
            try:
                connection.sendall(bytes(pick.choice((1, 100, 1460, 5000, 20000))))
            except OSError:
                pass                # The Pi refuses a connection while others wait.
            if count % 4 == 0:      # With this option, closing sends a reset.
                connection.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("hh", 1, 0))
        time.sleep(0.01)
    return count


def last_connection(record):
    """Return the bytes sent to the Pi in the last connection of a pcap file, and how many of them it acknowledged."""
    with open(record, "rb") as file:
        data = file.read()
    at = 24
    pc = start = None
    sent = taken = 0
    while at + 16 <= len(data):
        size = struct.unpack_from("<I", data, at + 8)[0]
        frame = data[at + 16:at + 16 + size]
        at += 16 + size
        if frame[12:14] != b"\x08\x00" or frame[23] != socket.IPPROTO_TCP:
            continue
        tcp = 14 + (frame[14] & 15) * 4
        source, target, sequence, acknowledged = struct.unpack_from(">HHII", frame, tcp)
        flags = frame[tcp + 13]
        syn, reset, ack = flags & 2, flags & 4, flags & 16
        if target == PORT and syn:
            pc, start, sent, taken = source, sequence, 0, 0
        elif target == PORT and source == pc:
            length = struct.unpack_from(">H", frame, 16)[0] - (tcp - 14) - (frame[tcp + 12] >> 4) * 4
            if length:
                sent = max(sent, sequence + length - start - 1 & 0xFFFFFFFF)
        elif source == PORT and target == pc and ack and not reset:
            taken = max(taken, acknowledged - start - 1 & 0xFFFFFFFF)
    return sent, min(taken, sent)       # The PC's FIN counts as one byte more.


def try_run(number, name, card):
    """Return a line on what happened. Raise Failed when the run does not pass."""
    address = f"127.0.0.{11 + number}"
    base = os.path.join(TEST, name)
    log, record, image = base + ".log", base + ".pcap", base + ".img"
    shutil.copyfile(card, image)
    # Trap: with restrict=on, QEMU's DHCP answer names no gateway, and Circle does not take the address.
    command = [QEMU, "-M", "raspi3b", "-kernel", KERNEL, "-drive", f"file={image},if=sd,format=raw", "-semihosting",
               "-display", "none", "-append", "width=800 height=600", "-serial", "file:" + log, "-monitor", "none",
               "-device", "usb-kbd", "-netdev", f"user,id=n0,hostfwd=tcp:{address}:{PORT}-:{PORT}",
               "-device", "usb-net,netdev=n0", "-object", f"filter-dump,id=f0,netdev=n0,file={record}"]
    qemu = subprocess.Popen(command, stdin=subprocess.DEVNULL)
    start = time.monotonic()
    try:
        while "The Pi has the address" not in read(log):
            if qemu.poll() is not None or time.monotonic() - start > JOIN:
                raise Failed(f"no address after {time.monotonic() - start:.0f} s")
            time.sleep(0.5)
        text = f"address after {time.monotonic() - start:.0f} s, "
        if name == "slow":
            count = netload(address, "-time", "30", "-rate", "12")
        elif name == "full":
            count = netload(address, "-time", "30")
        else:
            text += f"{flood(address, 15):,} connections, "
            time.sleep(3)
            count = netload(address, "-time", "10", "-rate", "50")
        lines = read(log).count(" video: ")
        time.sleep(AFTER)
        if qemu.poll() is not None:
            raise Failed(f"QEMU ended by itself with {qemu.returncode & 0xFFFFFFFF:#x}")
        if read(log).count(" video: ") == lines:
            raise Failed("the status line stopped")
    finally:
        qemu.kill()
        qemu.wait()
        os.remove(image)
    sent, taken = last_connection(record)
    if not count == sent == taken:
        raise Failed(f"netload.py sent {count:,} bytes, QEMU passed on {sent:,}, the Pi acknowledged {taken:,}")
    return text + f"{count:,} bytes sent and acknowledged"


def test(names):
    if not os.path.exists(KERNEL):
        sys.exit("qemunet: no kernel. Run: python tools/qemunet.py build")
    shutil.rmtree(TEST, ignore_errors=True)
    card = os.path.join(TEST, "card.img")
    make_card(card)
    failed = []

    def one(number, name):
        try:
            text = "passed: " + try_run(number, name, card)
        except Exception as error:
            text = f"FAILED: {error}"
            failed.append(name)
        with screen:
            print(f"{name:6}{text}", flush=True)

    threads = [threading.Thread(target=one, args=pair) for pair in enumerate(names)]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    os.remove(card)
    if failed:
        sys.exit(1)


def main():
    parser = argparse.ArgumentParser(description="Test the network next to the running X16 in QEMU.")
    commands = parser.add_subparsers(dest="command", required=True)
    for_build = commands.add_parser("build", help="make the kernel for the test")
    for_build.add_argument("-upstream", metavar="FOLDER", default=os.path.join(ROOT, "upstream"))
    for_test = commands.add_parser("test", help="run the kernel in QEMU and send it data")
    for_test.add_argument("runs", nargs="*", metavar="RUN", help="slow, full or flood; all three without it")
    picked = parser.parse_args()
    if picked.command == "build":
        build(picked.upstream)
        return
    unknown = set(picked.runs) - set(RUNS)
    if unknown:
        parser.error("no such run: " + ", ".join(sorted(unknown)))
    test(list(dict.fromkeys(picked.runs)) or RUNS)


if __name__ == "__main__":
    main()
