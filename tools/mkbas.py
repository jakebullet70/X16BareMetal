"""Turn BASIC listings into X16 programs that LOAD reads.

    python tools/mkbas.py ROM FOLDER OUT

Each NAME.BAS in FOLDER becomes OUT/NAME.PRG. ROM is an X16 ROM image; the keywords come from its
BASIC, in bank 4. A listing is upper-case ASCII, one numbered line a row, the numbers going up. Exit
status 1 when a line breaks these rules.
"""

import os
import struct
import sys

BANK = 4 * 0x4000
# The three keyword tables, at .reslst, .reslst2 and .reslst3 in x16emu's basic.sym. The first gives
# the tokens from $80. The other two run on as one table of $CE and a second byte: the statements
# from $80, then the functions from $D0.
TABLES = (0xC142, 0xC242, 0xC32C)
FIRST_FUNCTION = "VPEEK"
START = 0x0801


def table(rom, address):
    """Return the keywords of the table at address, which ends with a zero byte."""
    at = BANK + address - 0xC000
    words, word = [], ""
    while rom[at]:
        word += chr(rom[at] & 0x7F)
        if rom[at] & 0x80:
            words.append(word)
            word = ""
        at += 1
    return words


def keywords(rom):
    """Return (keyword, token bytes) pairs in the order BASIC looks for them."""
    first, second, third = (table(rom, a) for a in TABLES)
    if first[0] != "END" or second[0] != "MON" or FIRST_FUNCTION not in third:
        sys.exit("mkbas: this ROM's BASIC has its keywords elsewhere")
    pairs = [(w, bytes([0x80 + n])) for n, w in enumerate(first)]
    more = second + third
    split = more.index(FIRST_FUNCTION)
    pairs += [(w, bytes([0xCE, 0x80 + n])) for n, w in enumerate(more[:split])]
    pairs += [(w, bytes([0xCE, 0xD0 + n])) for n, w in enumerate(more[split:])]
    return pairs


def crunch(text, words):
    """Return the tokens of one line's text. Quotes, and what follows REM and DATA, stay as typed."""
    out, at, quoted, data = bytearray(), 0, False, False
    while at < len(text):
        c = text[at]
        if c == '"':
            quoted = not quoted
        if c == ":" and not quoted:
            data = False
        if not quoted and not data and c != '"':
            for word, token in words:
                if text.startswith(word, at):
                    out += token
                    at += len(word)
                    break
            else:
                word = None
            if word == "REM":
                return bytes(out) + text[at:].encode("ascii")
            if word:
                data = word == "DATA"
                continue
        out.append(ord(c))
        at += 1
    return bytes(out)


def program(listing, words, name):
    """Return the .PRG file of a listing."""
    out, address, last = bytearray(struct.pack("<H", START)), START, -1
    for row in listing.splitlines():
        if not row.strip():
            continue
        number, _, text = row.partition(" ")
        if not number.isdigit() or int(number) <= last or not row.isascii() or row != row.upper():
            sys.exit(f"mkbas: {name}: bad line: {row}")
        last = int(number)
        body = struct.pack("<H", last) + crunch(text, words) + b"\0"
        address += 2 + len(body)
        out += struct.pack("<H", address) + body
    return bytes(out + b"\0\0")


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    rom_name, folder, out = sys.argv[1:]
    with open(rom_name, "rb") as f:
        words = keywords(f.read())
    os.makedirs(out, exist_ok=True)
    for name in sorted(os.listdir(folder)):
        base, ext = os.path.splitext(name)
        if ext.upper() != ".BAS":
            continue
        with open(os.path.join(folder, name), encoding="utf-8") as f:
            data = program(f.read(), words, name)
        with open(os.path.join(out, base + ".PRG"), "wb") as f:
            f.write(data)
        print(f"{base}.PRG {len(data)} bytes")


main()
