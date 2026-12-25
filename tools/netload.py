"""Send data to a Pi while its X16 runs, to measure what the network costs.

    python tools/netload.py ADDRESS [-rate KB] [-time SECONDS]

ADDRESS is the one in the Pi's status line, after "net". The Pi needs a kernel built with TIMING=1 and the
line network=on in x16bm.txt. It drops the data. Nothing goes to its card.

-rate is the speed in KB a second, of 1,000 bytes. Without it the script sends as fast as the Pi takes
the data. 12 is about what the X16's network card can take, 115,200 baud. -time is 60 without it.

The script prints the speed every 5 seconds. Exit status 1 when the Pi does not answer.

host/circle/online.cpp is the other end.
"""

import argparse
import socket
import sys
import time

PORT = 6503
SILENCE = 30                        # seconds without an answer before the script gives up
REPORT = 5
BLOCK = 65536


def main():
    parser = argparse.ArgumentParser(description="Send data to a Pi while its X16 runs.")
    parser.add_argument("address")
    parser.add_argument("-rate", type=float, metavar="KB", help="the speed in KB a second")
    parser.add_argument("-time", type=float, metavar="SECONDS", default=60)
    picked = parser.parse_args()
    if picked.rate is not None and picked.rate <= 0:
        parser.error("-rate must be more than 0")

    # With a rate, ten blocks a second.
    block = bytes(BLOCK if picked.rate is None else max(1, int(picked.rate * 100)))
    try:
        with socket.create_connection((picked.address, PORT), SILENCE) as connection:
            start = shown = time.monotonic()
            sent = sent_then = 0
            while (now := time.monotonic()) - start < picked.time:
                if now - shown >= REPORT:
                    print(f"{now - start:4.0f} s  {(sent - sent_then) / (now - shown) / 1000:8.1f} KB/s", flush=True)
                    shown, sent_then = now, sent
                if picked.rate is not None and sent > (now - start) * picked.rate * 1000:
                    time.sleep(0.01)
                    continue
                connection.sendall(block)
                sent += len(block)
            seconds = time.monotonic() - start
    except OSError as error:
        sys.exit(f"netload: {picked.address}: {error}")
    print(f"{sent:,} bytes in {seconds:.1f} s, {sent / seconds / 1000:.1f} KB/s")


if __name__ == "__main__":
    main()
