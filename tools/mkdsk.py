#!/usr/bin/env python3
"""mkdsk.py - build a bootable Apple II disk image (.dsk) without DOS.

    python3 tools/mkdsk.py BOOT.bin PROGRAM.bin -o GAME.dsk [--load 0x6000]
                           [--run 0x6000] [--crc]

BOOT.bin is the 256-byte boot sector from platforms/apple2/boot.s. Its
last 6 bytes are a parameter block that this tool fills in:

    $FA-$FB  "PB"       magic (checked)
    $FC      load page  (high byte of --load)
    $FD      pages      number of 256-byte pages to load
    $FE-$FF  run        start address (--run, default = --load)

Disk layout (16 sectors per track, 256 bytes per sector, 35 tracks):

    track 0, physical sector 0      the boot sector
    program page n                  track 1 + n // 16, physical sector n % 16

A .dsk file stores the sectors of a track in DOS 3.3 order: physical
sector p is the image's sector (7 * p) mod 15 (p = 15 stays 15), the
same table emulators use to turn a .dsk into a disk track. The image has
no DOS and no catalog: it only boots.

--crc appends a CRC-16 (CCITT, polynomial $1021, start $FFFF; high byte
first) of the program to the program before it is written, so a test
program can check that every page arrived in the right place.
"""

import argparse
import sys

TRACKS = 35
SECTORS = 16
SECTOR_SIZE = 256
TRACK_SIZE = SECTORS * SECTOR_SIZE
DSK_SIZE = TRACKS * TRACK_SIZE          # 143,360 bytes
FIRST_TRACK = 1                         # program starts on track 1
PARAMS = 0xFA                           # parameter block in the boot sector


def dos_sector(phys):
    """Image (DOS 3.3 order) sector that holds physical sector phys."""
    return 15 if phys == 15 else (phys * 7) % 15


def crc16(data, crc=0xFFFF):
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else (crc << 1)
            crc &= 0xFFFF
    return crc


def build(boot, prog, load, run):
    """Return the 143,360-byte disk image."""
    if len(boot) != SECTOR_SIZE:
        raise ValueError(f"boot sector is {len(boot)} bytes, must be 256")
    if boot[0] != 1:
        raise ValueError("boot sector byte 0 must be 1 (sectors for the PROM)")
    if boot[PARAMS:PARAMS + 2] != b"PB":
        raise ValueError("boot sector has no 'PB' parameter block at $FA")
    if load & 0xFF:
        raise ValueError(f"load address ${load:04X} is not page aligned")
    pages = (len(prog) + SECTOR_SIZE - 1) // SECTOR_SIZE
    page0 = load >> 8
    if pages == 0:
        raise ValueError("program is empty")
    if page0 < 0x09:
        raise ValueError("load address below $0900 (boot sector, text screen)")
    if page0 + pages > 0xC0:
        raise ValueError(f"program ${load:04X} + {len(prog)} bytes runs past $BFFF")
    if FIRST_TRACK + (pages - 1) // SECTORS >= TRACKS:
        raise ValueError("program does not fit on the disk")

    boot = bytearray(boot)
    boot[PARAMS + 2] = page0
    boot[PARAMS + 3] = pages
    boot[PARAMS + 4] = run & 0xFF
    boot[PARAMS + 5] = run >> 8

    disk = bytearray(DSK_SIZE)
    disk[0:SECTOR_SIZE] = boot                  # track 0, physical 0 = image 0
    data = bytes(prog) + bytes(pages * SECTOR_SIZE - len(prog))
    for n in range(pages):
        track = FIRST_TRACK + n // SECTORS
        phys = n % SECTORS
        ofs = track * TRACK_SIZE + dos_sector(phys) * SECTOR_SIZE
        disk[ofs:ofs + SECTOR_SIZE] = data[n * SECTOR_SIZE:(n + 1) * SECTOR_SIZE]
    return bytes(disk), pages


def read_sector(disk, track, phys):
    """Physical sector of a .dsk image (for checks)."""
    ofs = track * TRACK_SIZE + dos_sector(phys) * SECTOR_SIZE
    return disk[ofs:ofs + SECTOR_SIZE]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("boot", help="256-byte boot sector (boot.s)")
    ap.add_argument("prog", help="program binary")
    ap.add_argument("-o", "--output", required=True, help="disk image to write")
    ap.add_argument("--load", type=lambda s: int(s, 0), default=0x6000,
                    help="load address, page aligned (default 0x6000)")
    ap.add_argument("--run", type=lambda s: int(s, 0), default=None,
                    help="start address (default: the load address)")
    ap.add_argument("--crc", action="store_true",
                    help="append a CRC-16 of the program (for the test disk)")
    args = ap.parse_args()

    with open(args.boot, "rb") as f:
        boot = f.read()
    with open(args.prog, "rb") as f:
        prog = f.read()
    run = args.load if args.run is None else args.run
    if args.crc:
        crc = crc16(prog)
        prog += bytes([crc >> 8, crc & 0xFF])
    try:
        disk, pages = build(boot, prog, args.load, run)
    except ValueError as e:
        sys.exit(f"mkdsk.py: {e}")
    with open(args.output, "wb") as f:
        f.write(disk)
    end = args.load + len(prog) - 1
    last_track = FIRST_TRACK + (pages - 1) // SECTORS
    note = f", CRC ${crc:04X}" if args.crc else ""
    print(f"Built {args.output}: ${args.load:04X}-${end:04X} ({len(prog)} bytes, "
          f"{pages} sectors, tracks {FIRST_TRACK}-{last_track}{note}), run ${run:04X}")


if __name__ == "__main__":
    main()
