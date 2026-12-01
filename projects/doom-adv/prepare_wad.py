#!/usr/bin/env python3
"""Wrap an already converted, user-supplied IWAD; never downloads game data."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

MAGIC = b"EHDOOM01"
HEADER_SIZE = 64


def load_wad(path: Path) -> bytes:
    data = path.read_bytes()
    if path.suffix.lower() == ".c":
        # Accept the exact upstream converter's C-array output, not arbitrary C.
        match = re.search(rb"const unsigned char doom_iwad(?:_builtin)?\[\d+UL\]\s*=\s*\{(.*?)\};", data, re.S)
        if not match:
            raise ValueError("expected a GbaWadUtil doom_iwad C array")
        data = bytes(int(value, 16) for value in re.findall(rb"0x([0-9a-fA-F]{2})\b", match[1]))
    return data


def wrap_wad(wad: bytes) -> bytes:
    if len(wad) < 12 or wad[:4] != b"IWAD":
        raise ValueError("expected a converted IWAD, not a merged firmware image")
    count, directory = struct.unpack_from("<II", wad, 4)
    if not count or directory < 12 or directory > len(wad) or count > (len(wad) - directory) // 16:
        raise ValueError("invalid IWAD directory")
    names = set()
    for i in range(count):
        offset, size, name = struct.unpack_from("<II8s", wad, directory + i * 16)
        if offset > len(wad) or size > len(wad) - offset:
            raise ValueError("IWAD lump is outside the file")
        names.add(name.rstrip(b"\0"))
    if not {b"PLAYPAL", b"COLORMAP", b"TEXTURE1"}.issubset(names):
        raise ValueError("missing core IWAD resources")
    # Stock Doom SEGS/LINEDEFS are not compatible with this GBA engine. A
    # conversion acknowledgement is also required by the CLI below.
    for i in range(count):
        _, size, name = struct.unpack_from("<II8s", wad, directory + i * 16)
        if name.rstrip(b"\0") == b"SEGS" and size % 32:
            raise ValueError("SEGS are not in this port's converted 32-byte format")
    header = struct.pack("<8sII32s16x", MAGIC, len(wad), 1, hashlib.sha256(wad).digest())
    return header + wad


def plan_partitions(app_size: int, wad_image_size: int) -> dict:
    app_slot = (app_size + 0xffff) & ~0xffff
    wad_slot = (wad_image_size + 0xfff) & ~0xfff
    if app_size <= 0 or wad_image_size <= 0 or 0x220000 + app_slot + wad_slot > 0x800000:
        raise ValueError("app + IWAD do not fit the ADV's 8 MiB flash after the immutable EspHub prefix")
    return {"partitions": [
        {"label": "app", "type": "app", "subtype": "ota_2", "size": app_slot},
        {"label": "doom_wad", "type": "data", "subtype": "0x40", "size": wad_slot},
    ]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True, help="converted IWAD or GbaWadUtil C-array output")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--app-bin", type=Path, help="built app.bin; required to generate a checked layout")
    parser.add_argument("--layout-output", type=Path, help="write a layout proposal; does not flash or erase anything")
    parser.add_argument("--converted", action="store_true", required=True,
                        help="acknowledge input was converted for the pinned GBADoom format; stock IWADs do not work")
    args = parser.parse_args()
    try:
        image = wrap_wad(load_wad(args.input))
        layout = None
        if args.layout_output:
            if not args.app_bin:
                raise ValueError("--layout-output requires --app-bin")
            app = args.app_bin.read_bytes()
            if len(app) < 288 or app[0] != 0xe9:
                raise ValueError("--app-bin must be an ESP application image")
            layout = plan_partitions(len(app), len(image))
    except ValueError as error:
        parser.error(str(error))
    args.output.write_bytes(image)
    if layout is not None:
        args.layout_output.write_text(json.dumps(layout, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {len(image)} bytes; SHA-256 {hashlib.sha256(image).hexdigest()}")
    print("Only use assets you are authorized to use. This tool does not grant redistribution rights.")


if __name__ == "__main__":
    main()
