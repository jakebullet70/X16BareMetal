"""Read, make and compare SD card images with one FAT32 partition.

An image is read into a tree of Entry. The tree holds the names, the dates and the marks; the bytes of
a file are read when they are written. write() makes an image from a tree, compare() reads it back.

    with Image("X16.IMG") as old:
        root = old.root
        put(root, "GAMES", data_entry("MINE.PRG", data, when))
        write(root, "X16.IMG.new", 512, old.label)
        differences = compare(root, "X16.IMG.new", old.label)

An image has an MBR with one partition of type $0C at sector 2048. The partition has 512-byte sectors,
32 reserved sectors and 2 FATs. Each file's clusters follow each other.
"""

import array
import datetime
import hashlib
import os
import struct
import sys

SECTOR = 512
MEGABYTE = 1 << 20
CHUNK = 1 << 20
SIZES = (64, 256, 512, 1024, 2048)      # megabytes
PARTITION_START = 2048
RESERVED = 32
FATS = 2
LEAST_CLUSTERS = 65526                  # With fewer, other systems take the image for FAT16.
MOST_CLUSTER_SECTORS = 64
MOST_ENTRIES = 65536                    # in a folder
LABEL_MAX = 11
NAME_MAX = 255
NAME_BANNED = set('\\/:*?"<>|')
SHORT_CHARACTERS = set("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'()-@^_`{}~")
LONG_PART = 13                          # the characters of one long-name entry
ATTR_LABEL = 0x08
ATTR_FOLDER = 0x10
ATTR_ARCHIVE = 0x20
ATTR_LONG = 0x0F
LOWER_BASE = 0x08                       # The marks for lower case in an 8.3 name, at byte 12.
LOWER_EXTENSION = 0x10
END = 0x0FFFFFFF
FIRST_END = 0x0FFFFFF8                  # A link from here up ends the chain.


class ImageError(Exception):
    """An image, a name or a file that cannot be used. The text is for the user."""


class Entry:
    """A file or a folder on the card.

    name is the long name when there is one, else the 8.3 name. children is None for a file, else the
    folder's entries by key(name). read() gives the file's bytes in pieces. times is the six fields of
    a FAT entry: tenths, created time and date, read date, changed time and date. short is the 11-byte
    8.3 name, or None until write() picks one. long says that the name has long-name entries. mark is
    byte 12 of the FAT entry.
    """

    def __init__(self, name, times, children=None, size=0, read=None, attr=None):
        self.name = name
        self.times = times
        self.children = children
        self.size = size
        self.read = read
        self.attr = attr if attr is not None else (ATTR_ARCHIVE if children is None else ATTR_FOLDER)
        self.short = None
        self.long = short_name(name) is None or name != name.upper() if name else False
        self.mark = 0
        self.first = 0
        self.digest = None

    @property
    def is_folder(self):
        return self.children is not None


def key(name):
    """Return name as the FAT compares it: upper case, one character for one character."""
    return "".join(c.upper() if len(c.upper()) == 1 else c for c in name)


def dos_times(when):
    """Return the times of an Entry for a datetime. FAT dates go from 1980 to 2107."""
    if when.year < 1980:
        when = datetime.datetime(1980, 1, 1)
    elif when.year > 2107:
        when = datetime.datetime(2107, 12, 31)
    time = when.hour << 11 | when.minute << 5 | when.second // 2
    date = when.year - 1980 << 9 | when.month << 5 | when.day
    return 0, time, date, date, time, date


def new_root():
    return Entry("", dos_times(datetime.datetime.now()), {})


def data_entry(name, data, when):
    """Return the Entry of a file that holds the bytes data."""
    return Entry(name, dos_times(when), size=len(data), read=lambda: (data,))


def file_entry(name, path):
    """Return the Entry of a file on the PC."""
    def read():
        with open(path, "rb") as file:
            while data := file.read(CHUNK):
                yield data

    status = os.stat(path)
    when = datetime.datetime.fromtimestamp(max(status.st_mtime, 0))
    return Entry(name, dos_times(when), size=status.st_size, read=read)


def files(folder, prefix=""):
    """Yield (path, Entry) for everything in folder, each folder before what is in it."""
    for entry in folder.children.values():
        path = prefix + entry.name
        yield path, entry
        if entry.is_folder:
            yield from files(entry, path + "/")


def find(root, path):
    """Return the Entry at path, or None."""
    entry = root
    for name in path.split("/"):
        if entry is None or not entry.is_folder:
            return None
        entry = entry.children.get(key(name))
    return entry


def check_name(name, path):
    """Raise ImageError when the FAT cannot hold name."""
    if len(name.encode("utf-16-le", "surrogatepass")) // 2 > NAME_MAX:
        raise ImageError(f"{path}: the name is longer than {NAME_MAX} characters")
    if not name or set(name) & NAME_BANNED or any(ord(c) < 32 for c in name) or name[-1] in " .":
        raise ImageError(f"{path}: an SD card cannot hold this name")


def put(root, where, entry):
    """Put entry in the folder where of the tree and return True when it replaced a file.

    where is a path, or "" for the top folder. Its folders are made when they are not there. A folder
    that is there stays as it is.
    """
    path = f"{where}/{entry.name}" if where else entry.name
    folder = root
    for name in where.split("/") if where else ():
        check_name(name, path)
        child = folder.children.get(key(name))
        if child is None:
            child = folder.children[key(name)] = Entry(name, entry.times, {})
        if not child.is_folder:
            raise ImageError(f"{path}: {name} is a file on the card, not a folder")
        folder = child
    check_name(entry.name, path)
    there = folder.children.get(key(entry.name))
    if there is not None and there.is_folder != entry.is_folder:
        raise ImageError(f"{path}: the card has a {'folder' if there.is_folder else 'file'} of that name")
    if there is None or not there.is_folder:
        folder.children[key(entry.name)] = entry
    return there is not None and not there.is_folder


def sort(folder):
    """Put the entries of folder, and of the folders in it, in the order of their names."""
    folder.children = dict(sorted(folder.children.items()))
    for entry in folder.children.values():
        if entry.is_folder:
            sort(entry)


# 8.3 names and long names

def short_name(name):
    """Return the 11-byte 8.3 name of name, or None when it is not 8.3."""
    base, _, extension = name.upper().partition(".")
    if not 1 <= len(base) <= 8 or len(extension) > 3 or name.endswith("."):
        return None
    if not set(base + extension) <= SHORT_CHARACTERS:
        return None
    return (base.ljust(8) + extension.ljust(3)).encode("ascii")


def alias(name, taken):
    """Return an 11-byte 8.3 name BASE~N.EXT for name that is not in taken."""
    base, dot, extension = name.upper().rpartition(".")
    if not dot:
        base, extension = extension, ""
    base = "".join(c for c in base if c in SHORT_CHARACTERS) or "_"
    extension = "".join(c for c in extension if c in SHORT_CHARACTERS)[:3]
    for n in range(1, 1000000):
        tail = f"~{n}"
        short = ((base[:8 - len(tail)] + tail).ljust(8) + extension.ljust(3)).encode("ascii")
        if short not in taken:
            return short
    raise ImageError(f"{name}: no 8.3 name is left for it")


def pick_short_names(folder):
    """Give every entry of folder an 8.3 name of its own.

    A name that is 8.3 belongs to the entry of that name. The 8.3 name that an entry has from an image
    stays when it is free.
    """
    entries = list(folder.children.values())
    owners = {short_name(entry.name): entry for entry in entries}
    taken = set()
    for entry in [e for e in entries if e.short] + [e for e in entries if not e.short]:
        short = entry.short or short_name(entry.name)
        if short is None or short in taken or owners.get(short, entry) is not entry:
            short = alias(entry.name, taken | owners.keys())
            entry.long, entry.mark = True, 0
        entry.short = short
        taken.add(short)


def checksum(short):
    """Return the checksum of an 11-byte 8.3 name that its long-name entries hold."""
    total = 0
    for byte in short:
        total = (total & 1) << 7 | total >> 1
        total = total + byte & 0xFF
    return total


def long_units(name):
    data = name.encode("utf-16-le", "surrogatepass")
    return list(struct.unpack(f"<{len(data) // 2}H", data))


def long_count(entry):
    """Return how many long-name entries entry takes."""
    return -(-len(long_units(entry.name)) // LONG_PART) if entry.long else 0


def long_entries(name, short):
    """Return the long-name entries of name, which stand before the entry of its 8.3 name."""
    units = long_units(name)
    if len(units) % LONG_PART:
        units.append(0)
        units += [0xFFFF] * (-len(units) % LONG_PART)
    count = len(units) // LONG_PART
    total = checksum(short)
    entries = []
    for n in range(count):
        part = units[n * LONG_PART:(n + 1) * LONG_PART]
        order = n + 1 | (0x40 if n == count - 1 else 0)
        entries.append(struct.pack("<B5HBBB6HH2H", order, *part[:5], ATTR_LONG, 0, total,
                                   *part[5:11], 0, *part[11:13]))
    return b"".join(reversed(entries))


# Reading

class Image:
    """An image that is there. root is its tree and label its volume label.

    The files are read from the image when they are needed: keep it open until then.
    """

    def __init__(self, path):
        self.path = path
        self.file = open(path, "rb")
        try:
            self.mount()
            self.root = Entry("", dos_times(datetime.datetime.now()), {})
            self.used = bytearray(self.clusters + 2)
            self.walk(self.root, self.root_cluster, "")
        except struct.error:
            self.file.close()
            raise ImageError(f"{path} ends too early") from None
        except BaseException:
            self.file.close()
            raise

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

    def close(self):
        self.file.close()

    def damaged(self, what):
        return ImageError(f"{self.path} is damaged: {what}")

    def at(self, offset, count):
        self.file.seek(offset)
        return self.file.read(count)

    def mount(self):
        """Find the FAT32 partition, or a FAT32 file system with no partitions."""
        first = self.at(0, SECTOR)
        if first[510:] != b"\x55\xAA":
            raise ImageError(f"{self.path} is not an SD card image")
        start = 0
        for n in range(4):
            part = first[446 + 16 * n:462 + 16 * n]
            if part[4] in (0x0B, 0x0C):
                start = struct.unpack("<I", part[8:12])[0] * SECTOR
                break
        boot = self.at(start, SECTOR)
        size, self.cluster_sectors, reserved, fats = struct.unpack("<HBHB", boot[11:17])
        entries, small, _, fat16 = struct.unpack("<HHBH", boot[17:24])
        total, fat_sectors, flags = struct.unpack("<IIH", boot[32:42])
        self.root_cluster = struct.unpack("<I", boot[44:48])[0]
        if (size != SECTOR or entries or small or fat16 or not fat_sectors or not fats
                or self.cluster_sectors not in (1, 2, 4, 8, 16, 32, 64, 128)):
            raise ImageError(f"{self.path} has no FAT32 partition")
        self.cluster_bytes = self.cluster_sectors * SECTOR
        data = reserved + fats * fat_sectors
        self.data_start = start + data * SECTOR
        self.clusters = min((total - data) // self.cluster_sectors, fat_sectors * (SECTOR // 4) - 2)
        if self.clusters < 1:
            raise ImageError(f"{self.path} has no FAT32 partition")
        active = flags & 0x0F if flags & 0x80 else 0
        fat = self.at(start + (reserved + active * fat_sectors) * SECTOR, (self.clusters + 2) * 4)
        self.fat = array.array("I", fat)
        if len(self.fat) != self.clusters + 2:
            raise self.damaged("its FAT is not whole")
        if sys.byteorder == "big":
            self.fat.byteswap()
        self.label = boot[71:82].decode("latin-1").rstrip("\0 ")
        if self.label == "NO NAME":
            self.label = ""

    def claim(self, first, size, what):
        """Check the chain that starts at cluster first. Each cluster is in one chain only."""
        cluster, count = first, 0
        while cluster < FIRST_END:
            if not 2 <= cluster < self.clusters + 2 or self.used[cluster]:
                raise self.damaged(f"the clusters of {what}")
            self.used[cluster] = 1
            count += 1
            cluster = self.fat[cluster] & END
        if count * self.cluster_bytes < size:
            raise self.damaged(f"{what} is shorter than its size")

    def runs(self, first):
        """Yield the clusters of a chain as (first cluster, count) of clusters in a row."""
        start, count = first, 0
        cluster = first
        while True:
            if cluster == start + count:
                count += 1
            else:
                yield start, count
                start, count = cluster, 1
            cluster = self.fat[cluster] & END
            if cluster >= FIRST_END:
                yield start, count
                return

    def data(self, first, size, what):
        """Yield the bytes of a chain in pieces. With size None, all of its clusters."""
        if size == 0:
            return
        left = size
        for start, count in self.runs(first):
            offset = self.data_start + (start - 2) * self.cluster_bytes
            want = count * self.cluster_bytes
            if left is not None:
                want = min(want, left)
                left -= want
            while want:
                piece = self.at(offset, min(want, CHUNK))
                if not piece:
                    raise self.damaged(f"it ends inside {what}")
                yield piece
                offset += len(piece)
                want -= len(piece)
            if left == 0:
                return

    def walk(self, folder, first, prefix):
        """Read the folder that starts at cluster first into folder."""
        what = prefix or "the top folder"
        self.claim(first, 0, what)
        raw = b"".join(self.data(first, None, what))
        units, total = [], None
        for offset in range(0, len(raw), 32):
            raw_entry = raw[offset:offset + 32]
            if raw_entry[0] == 0:
                break
            attr = raw_entry[11]
            if raw_entry[0] == 0xE5:
                units, total = [], None
                continue
            if attr & 0x3F == ATTR_LONG:
                part = (struct.unpack("<5H", raw_entry[1:11]) + struct.unpack("<6H", raw_entry[14:26])
                        + struct.unpack("<2H", raw_entry[28:32]))
                if raw_entry[0] & 0x40:
                    units, total = [], raw_entry[13]
                units = list(part) + units
                if raw_entry[13] != total:
                    units, total = [], None
                continue
            long_part, long_total = units, total
            units, total = [], None
            if attr & ATTR_LABEL:
                if not prefix:
                    self.label = raw_entry[:11].decode("latin-1").rstrip()
                continue
            if raw_entry[:1] == b".":
                continue
            short = raw_entry[:11]
            name, is_long = plain_name(short, raw_entry[12]), False
            if long_part and long_total == checksum(short):
                if 0 in long_part:
                    long_part = long_part[:long_part.index(0)]
                name = struct.pack(f"<{len(long_part)}H", *long_part).decode("utf-16-le", "surrogatepass")
                is_long = True
            path = prefix + name
            cluster = (struct.unpack("<H", raw_entry[20:22])[0] << 16
                       | struct.unpack("<H", raw_entry[26:28])[0])
            size = struct.unpack("<I", raw_entry[28:32])[0]
            times = (raw_entry[13], *struct.unpack("<HHH", raw_entry[14:20]),
                     *struct.unpack("<HH", raw_entry[22:26]))
            is_folder = bool(attr & ATTR_FOLDER)
            entry = Entry(name, times, {} if is_folder else None, 0 if is_folder else size, None, attr)
            entry.short, entry.long, entry.mark = short, is_long, raw_entry[12]
            if key(name) in folder.children:
                raise self.damaged(f"it has {path} twice")
            folder.children[key(name)] = entry
            if is_folder:
                self.walk(entry, cluster, path + "/")
            else:
                if size or cluster:
                    self.claim(cluster, size, path)
                entry.read = lambda cluster=cluster, size=size, path=path: self.data(cluster, size, path)


def plain_name(short, mark):
    """Return an 11-byte 8.3 name as BASE.EXT."""
    if short[0] == 0x05:                # stands for $E5, which marks a deleted entry
        short = b"\xE5" + short[1:]
    base, extension = short[:8].decode("latin-1").rstrip(), short[8:].decode("latin-1").rstrip()
    if mark & LOWER_BASE:
        base = base.lower()
    if mark & LOWER_EXTENSION:
        extension = extension.lower()
    return base + ("." + extension if extension else "")


# Making

class Layout:
    """The layout of an image of so many megabytes, with the largest clusters that leave
    LEAST_CLUSTERS of them."""

    def __init__(self, megabytes):
        self.total = megabytes * MEGABYTE // SECTOR - PARTITION_START
        self.cluster_sectors = MOST_CLUSTER_SECTORS
        while True:
            self.clusters = (self.total - RESERVED) // self.cluster_sectors
            self.fat_sectors = -(-(self.clusters + 2) * 4 // SECTOR)
            self.data_start = RESERVED + FATS * self.fat_sectors
            self.clusters = (self.total - self.data_start) // self.cluster_sectors
            if self.clusters >= LEAST_CLUSTERS:
                break
            if self.cluster_sectors == 1:
                raise ImageError(f"{megabytes} MB is too small for FAT32")
            self.cluster_sectors //= 2
        self.cluster_bytes = self.cluster_sectors * SECTOR

    def needs(self, entry, is_root=False):
        """Return how many clusters entry itself takes, without what is in it."""
        if not entry.is_folder:
            return -(-entry.size // self.cluster_bytes)
        entries = 1 if is_root else 2           # the label, or . and ..
        entries += sum(1 + long_count(child) for child in entry.children.values())
        if entries > MOST_ENTRIES:
            raise ImageError(f"The folder {entry.name} has too many files")
        return max(1, -(-entries * 32 // self.cluster_bytes))

    def needs_all(self, root):
        return self.needs(root, True) + sum(self.needs(entry) for _, entry in files(root))


def fits(root):
    """Return {megabytes: the free part of the image, below 0 when the tree does not fit}."""
    free = {}
    for megabytes in SIZES:
        layout = Layout(megabytes)
        free[megabytes] = 1 - layout.needs_all(root) / layout.clusters
    return free


def best_size(root, least_free=0.25):
    """Return the smallest size that keeps least_free of the image free, else the largest that fits."""
    free = fits(root)
    for megabytes in SIZES:
        if free[megabytes] >= least_free:
            return megabytes
    if free[SIZES[-1]] >= 0:
        return SIZES[-1]
    raise ImageError(f"The files do not fit on an image of {SIZES[-1]} MB")


def label_bytes(label):
    """Return the 11 bytes of a volume label, or raise ImageError."""
    label = label.upper()
    if len(label) > LABEL_MAX or not set(label) <= SHORT_CHARACTERS | {" "} or label.startswith(" "):
        raise ImageError(f"The label {label!r} is not up to {LABEL_MAX} letters, digits and spaces")
    return label.ljust(LABEL_MAX).encode("ascii")


def fat_entry(short, attr, mark, times, first, size):
    tenths, made_time, made_date, read_date, time, date = times
    return struct.pack("<11sBBBHHHHHHHI", short, attr, mark, tenths, made_time, made_date, read_date,
                       first >> 16, time, date, first & 0xFFFF, size)


def folder_data(folder, parent_first, label):
    """Return the entries of folder. label is the volume label's 11 bytes for the top folder, else
    None."""
    data = bytearray()
    if label is None:
        data += fat_entry(b".          ", ATTR_FOLDER, 0, folder.times, folder.first, 0)
        data += fat_entry(b"..         ", ATTR_FOLDER, 0, folder.times, parent_first, 0)
    elif label.strip():
        data += fat_entry(label, ATTR_LABEL, 0, folder.times, 0, 0)
    for entry in folder.children.values():
        if entry.long:
            data += long_entries(entry.name, entry.short)
        data += fat_entry(entry.short, entry.attr, entry.mark, entry.times, entry.first, entry.size)
    return data


def write(root, path, megabytes, label, progress=lambda count: None):
    """Write the tree root as an image. progress gets the count of bytes after each piece.

    Each file's Entry gets the digest of the bytes, which compare() needs.
    """
    volume = label_bytes(label)
    pick_short_names(root)
    for _, entry in files(root):
        if entry.is_folder:
            pick_short_names(entry)
    layout = Layout(megabytes)
    if layout.needs_all(root) > layout.clusters:
        raise ImageError(f"The files do not fit on an image of {megabytes} MB")
    fat = array.array("I", bytes((layout.clusters + 2) * 4))
    fat[0], fat[1] = 0x0FFFFFF8, END
    free = 2

    def allocate(entry, is_root=False):
        nonlocal free
        count = layout.needs(entry, is_root)
        entry.first = free if count else 0
        for n in range(free, free + count):
            fat[n] = n + 1
        if count:
            fat[free + count - 1] = END
        free += count

    allocate(root, True)
    for _, entry in files(root):
        allocate(entry)

    boot = bytearray(SECTOR)
    boot[0:11] = b"\xEB\x58\x90X16BM   "
    struct.pack_into("<HBHBHHBHHHII", boot, 11, SECTOR, layout.cluster_sectors, RESERVED, FATS, 0, 0,
                     0xF8, 0, 32, 64, PARTITION_START, layout.total)
    struct.pack_into("<IHHIHH", boot, 36, layout.fat_sectors, 0, 0, root.first, 1, 6)
    struct.pack_into("<BBBI11s8s", boot, 64, 0x80, 0, 0x29, 0x16161616,
                     volume if volume.strip() else b"NO NAME    ", b"FAT32   ")
    boot[510:] = b"\x55\xAA"
    info = bytearray(SECTOR)
    struct.pack_into("<I", info, 0, 0x41615252)
    struct.pack_into("<III", info, 484, 0x61417272, layout.clusters + 2 - free,
                     free if free < layout.clusters + 2 else 0xFFFFFFFF)
    struct.pack_into("<I", info, 508, 0xAA550000)
    mbr = bytearray(SECTOR)
    mbr[446:462] = struct.pack("<B3sB3sII", 0, b"\xFE\xFF\xFF", 0x0C, b"\xFE\xFF\xFF", PARTITION_START,
                               layout.total)
    mbr[510:] = b"\x55\xAA"
    if sys.byteorder == "big":
        fat.byteswap()

    with open(path, "wb") as out:
        def seek(sector):
            out.seek((PARTITION_START + sector) * SECTOR)

        def write_data(entry, pieces):
            seek(layout.data_start + (entry.first - 2) * layout.cluster_sectors)
            for piece in pieces:
                out.write(piece)

        def write_file(entry, path_on_card):
            digest, count = hashlib.sha256(), 0

            def pieces():
                nonlocal count
                for piece in entry.read():
                    digest.update(piece)
                    count += len(piece)
                    if count > entry.size:
                        break
                    yield piece
                    progress(len(piece))

            if entry.size:
                write_data(entry, pieces())
            if count != entry.size:
                raise ImageError(f"{path_on_card} changed while it was read")
            entry.digest = digest.digest()

        def write_folder(folder, parent_first, volume_label, prefix):
            write_data(folder, [folder_data(folder, parent_first, volume_label)])
            for entry in folder.children.values():
                if entry.is_folder:
                    # A folder's ".." names the top folder as cluster 0.
                    write_folder(entry, 0 if folder is root else folder.first, None,
                                 prefix + entry.name + "/")
                else:
                    write_file(entry, prefix + entry.name)

        out.write(mbr)
        for first in (0, 6):
            seek(first)
            out.write(boot)
            out.write(info)
        for n in range(FATS):
            seek(RESERVED + n * layout.fat_sectors)
            out.write(fat.tobytes())
        write_folder(root, 0, volume, "")
        out.truncate(megabytes * MEGABYTE)


def compare(root, path, label, progress=lambda count: None):
    """Read the image at path and return what is not the same as the tree root, as lines of text.

    root is the tree that write() was given.
    """
    wrong = []
    with Image(path) as made:
        if made.label != label.upper().rstrip():
            wrong.append(f"the label is {made.label!r}")
        want, got = list(files(root)), list(files(made.root))
        if [name for name, _ in want] != [name for name, _ in got]:
            missing = {name for name, _ in want} ^ {name for name, _ in got}
            return wrong + (sorted(missing) or ["the order of the files"])
        for (name, old), (_, new) in zip(want, got):
            for field in ("short", "long", "mark", "attr", "times", "size"):
                if getattr(old, field) != getattr(new, field):
                    wrong.append(f"{name}: {field}")
            if not old.is_folder:
                digest = hashlib.sha256()
                for piece in new.read():
                    digest.update(piece)
                    progress(len(piece))
                if digest.digest() != old.digest:
                    wrong.append(f"{name}: the bytes")
    return wrong


def install(new, path):
    """Give the image new its name path. An image that is there gets .bak after its name."""
    if os.path.exists(path):
        os.replace(path, path + ".bak")
    os.replace(new, path)
