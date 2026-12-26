"""Send files to the Pi's SD card over the network.

    python tools/send.py ADDRESS FILE [FILE ...]

ADDRESS is the one that the Pi shows after the key R in its boot menu, such as 192.168.1.23. An address
can end in a port, as in 127.0.0.1:6502. Each FILE goes to the card's root under its own name. A file with
that name stays on the card with .bak after its name. After the last file the Pi restarts.

The Pi reads each file back from the card and compares its checksum before the file gets its name. The
script stops at the first file that fails, and the Pi does not restart. The file with that name on the card
is then the one from before.

6502DOS.IMG, the X16's card, holds the user's files, so the script does not send one.

Exit status 1 when a file cannot be read, the Pi does not answer, or a file fails.

host/circle/receive.cpp is the other end and describes the requests.
"""

import argparse
import os
import socket
import sys
import time
import zlib

PORT = 6502
SILENCE = 30                        # seconds without an answer before the script gives up
CHECK = 1 << 20                     # and one more for each CHECK bytes, while the Pi reads the file back
BLOCK = 65536
X16_CARD = "6502DOS.IMG"


def connect(address):
    host, _, port = address.partition(":")
    return socket.create_connection((host, int(port or PORT)), SILENCE)


def answer(connection):
    """Return the Pi's next line, without its line feed."""
    line = b""
    while not line.endswith(b"\n"):
        part = connection.recv(256)
        if not part:
            raise ConnectionError("the Pi closed the connection")
        line += part
    return line.decode("ascii", "replace").strip()


def expect(connection, word):
    """Read the Pi's next line and raise when it is not word."""
    line = answer(connection)
    if line != word:
        raise ConnectionError(line.removeprefix("ERROR "))


def send(address, name, data):
    """Send one file. Return when the Pi has it on its card, checked."""
    with connect(address) as connection:
        connection.sendall(f"PUT {len(data)} {zlib.crc32(data):x} {name}\n".encode("ascii"))
        expect(connection, "SEND")
        for start in range(0, len(data), BLOCK):
            connection.sendall(data[start:start + BLOCK])
            done = min(start + BLOCK, len(data))
            print(f"\r{name}: {done * 100 // len(data)}%", end="", flush=True)
        connection.settimeout(SILENCE + len(data) // CHECK)
        expect(connection, "OK")


def main():
    parser = argparse.ArgumentParser(prog="SEND", description="Send files to the Pi's SD card.")
    parser.add_argument("address", help="the address that the Pi shows, such as 192.168.1.23")
    parser.add_argument("files", nargs="+", metavar="FILE", help="a file for the card's root")
    options = parser.parse_args()

    # Every file is read first, so a wrong name stops the script before anything is sent.
    files = []
    for path in options.files:
        name = os.path.basename(path)
        if name.upper() == X16_CARD:
            sys.exit(f"{name} holds the X16's own files; it is not sent")
        if not name.isascii():
            sys.exit(f"{name}: the card takes only plain ASCII names")
        try:
            with open(path, "rb") as file:
                files.append((name, file.read()))
        except OSError as error:
            sys.exit(f"{path}: {error.strerror}")

    name = options.address
    try:
        for name, data in files:
            start = time.monotonic()
            send(options.address, name, data)
            print(f"\r{name}: {len(data):,} bytes, saved and checked, {time.monotonic() - start:.1f} s")
        name = "restart"
        with connect(options.address) as connection:
            connection.sendall(b"RESTART\n")
            expect(connection, "OK")
    except (OSError, ValueError) as error:
        sys.exit(f"\r{name}: {error}")
    print("The Pi restarts.")


if __name__ == "__main__":
    main()
