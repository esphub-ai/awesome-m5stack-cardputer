#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the Meshtastic QEMU simulation image and run it on Espressif QEMU (esp32s3).

Simulation only: Arduino `Serial` is routed to UART0 and the ST7789 pixel stream
is mirrored to QEMU's virtual RGB panel. Everything else is the release source.
QEMU has no SX1262, GNSS, TCA8418, ES8311, Wi-Fi or USB model, so this checks
boot, storage, NVS handling, the Meshtastic main loop and the on-screen UI only.

Run from the repository root with ESP-IDF v5.5.4 exported:
  python3 projects/meshtastic/qemu/simulate.py --qemu qemu-system-xtensa --out /tmp/mt-sim

With --pty, UART0 (the Meshtastic serial API) is also exposed as a pseudo-terminal
so the official client can talk to the simulated node while a script runs, e.g.
  meshtastic --port /dev/pts/N --info
"""

import argparse
import binascii
import json
import os
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import sys
import time
import zlib

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts"))
import build  # noqa: E402  (repository build helpers: partition layout, boards)

APP_OFFSET = 0x220000
OTADATA_OFFSET = 0xF000


def build_sim(work: Path) -> Path:
    board = build.BOARDS["m5stack/cardputer-adv"]
    work.mkdir(parents=True, exist_ok=True)
    partitions, _ = build.build_partitions(board["flash_mb"], None, work)
    project = work / "project"
    if project.exists():
        shutil.rmtree(project)
    shutil.copytree(build.COMMON_APP, project)
    with (project / "sdkconfig.defaults").open("a", encoding="utf-8") as defaults:
        defaults.write("\n" + (HERE.parent / "sdkconfig.defaults").read_text(encoding="utf-8") + "\n")
        defaults.write(f'CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="{partitions}"\n')
        defaults.write("CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y\n")
    shutil.copy(HERE / "idf_component.yml", project / "main" / "idf_component.yml")
    env = dict(os.environ, IDF_TARGET="esp32s3", EH_PROJECT_DIR=str(HERE))
    subprocess.run([
        "idf.py", "-C", str(project), "-B", str(work / "build"),
        f"-DSDKCONFIG={work / 'sdkconfig'}", "-DPROJECT_VER=0.0.0-qemu",
        f"-DEH_SDK_TAG={build.read_sdk_tag()}", f"-DEH_PROJECT_DIR={HERE}",
        "-DEH_APP_NAME=meshtastic", "-DEH_BOARD_ID=m5stack/cardputer-adv", "-DEH_M5_BOARD_ID=24",
        "app", "bootloader", "partition-table",
    ], env=env, check=True)
    return work / "build"


def otadata_for_slot(index: int) -> bytes:
    """Two otadata sectors whose first entry boots OTA slot `index` (app = ota_2)."""
    seq = index + 1
    entry = struct.pack("<I20sII", seq, b"\xff" * 20, 0xFFFFFFFF,
                        binascii.crc32(struct.pack("<I", seq), 0xFFFFFFFF) & 0xFFFFFFFF)
    sector = entry + b"\xff" * (0x1000 - len(entry))
    return sector + b"\xff" * 0x1000


def flash_image(build_dir: Path, out: Path, app_bin: Path | None) -> Path:
    desc = json.loads((build_dir / "project_description.json").read_text(encoding="utf-8"))
    image = bytearray(b"\xff" * (8 << 20))

    def put(offset: int, data: bytes) -> None:
        image[offset:offset + len(data)] = data

    put(0x0, (build_dir / "bootloader" / "bootloader.bin").read_bytes())
    put(0x8000, (build_dir / "partition_table" / "partition-table.bin").read_bytes())
    put(OTADATA_OFFSET, otadata_for_slot(2))
    put(APP_OFFSET, (app_bin or build_dir / desc["app_bin"]).read_bytes())
    path = out / "flash.bin"
    path.write_bytes(image)
    return path


def ppm_to_png(ppm: bytes, path: Path, scale: int = 3) -> None:
    header, rest = ppm.split(b"\n", 1)
    assert header == b"P6"
    dims, rest = rest.split(b"\n", 1)
    width, height = map(int, dims.split())
    _, pixels = rest.split(b"\n", 1)
    rows = []
    for y in range(height):
        line = pixels[y * width * 3:(y + 1) * width * 3]
        wide = b"".join(line[x * 3:x * 3 + 3] * scale for x in range(width))
        rows.extend([b"\x00" + wide] * scale)

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width * scale, height * scale, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b"")
    path.write_bytes(png)


class Qmp:
    def __init__(self, path: Path):
        for _ in range(100):
            try:
                self.sock = socket.socket(socket.AF_UNIX)
                self.sock.connect(str(path))
                break
            except OSError:
                time.sleep(0.1)
        self.file = self.sock.makefile("rw")
        self.file.readline()
        self.cmd("qmp_capabilities")

    def cmd(self, name: str, **args) -> dict:
        self.file.write(json.dumps({"execute": name, "arguments": args}) + "\n")
        self.file.flush()
        while True:
            reply = json.loads(self.file.readline())
            if "return" in reply or "error" in reply:
                return reply


def send_keys(args: argparse.Namespace, elf: Path, keys: bytes) -> None:
    """Write keys into the firmware's mailbox over QEMU's GDB stub (no UART needed)."""
    for start in range(0, len(keys), 60):
        chunk = keys[start:start + 60]
        commands = ["set confirm off", f"target remote 127.0.0.1:{args.gdb_port}"]
        commands += [f"set var meshtastic_qemu_keys.data[{i}] = {b}" for i, b in enumerate(chunk)]
        commands += [f"set var meshtastic_qemu_keys.len = {len(chunk)}", "detach"]
        cmd = [args.gdb, "-q", "-batch", "-nx"] + [arg for c in commands for arg in ("-ex", c)] + [str(elf)]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
        time.sleep(0.4 * len(chunk) + 0.5)  # firmware paces 300 ms per key


def run(args: argparse.Namespace) -> None:
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    build_dir = args.build_dir or build_sim(out / "work")
    flash = flash_image(build_dir, out, args.app_bin)
    elf = build_dir / json.loads((build_dir / "project_description.json").read_text(encoding="utf-8"))["app_elf"]
    qmp_path = out / "qmp.sock"
    qmp_path.unlink(missing_ok=True)
    log = (out / "qemu.log").open("wb")
    qemu = subprocess.Popen([
        args.qemu, "-machine", "esp32s3", "-display", "none",
        "-drive", f"file={flash},if=mtd,format=raw",
        # UART0: console + Meshtastic Serial, logged to uart0.log (and a pty with --pty).
        # Keys go through the GDB stub.
        *(["-chardev", f"pty,id=uart0,logfile={out / 'uart0.log'}", "-serial", "chardev:uart0"]
          if args.pty else ["-serial", f"file:{out / 'uart0.log'}"]),
        "-gdb", f"tcp:127.0.0.1:{args.gdb_port}",
        "-qmp", f"unix:{qmp_path},server,nowait",
    ], stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
    try:
        qmp = Qmp(qmp_path)
        if args.pty:
            reply = qmp.cmd("query-chardev")
            for dev in reply.get("return", []):
                if dev.get("label") == "uart0":
                    print(f"UART0 pty: {dev['filename'].removeprefix('pty:')}", flush=True)
        steps = json.loads(args.script.read_text(encoding="utf-8")) if args.script else [{"wait": args.seconds, "shot": "boot"}]
        for step in steps:
            time.sleep(step.get("wait", 0))
            if "keys" in step:
                send_keys(args, elf, "".join(step["keys"]).encode("latin-1"))
                time.sleep(step.get("settle", 1.0 + 0.3 * len("".join(step["keys"]))))
            if "shot" in step:
                ppm = out / f"{step['shot']}.ppm"
                reply = qmp.cmd("screendump", filename=str(ppm))
                if "error" in reply:
                    print(f"screendump failed: {reply['error']}", file=sys.stderr)
                else:
                    ppm_to_png(ppm.read_bytes(), out / f"{step['shot']}.png", args.scale)
                    ppm.unlink()
                    print(f"captured {step['shot']}.png", flush=True)
    finally:
        qemu.terminate()
        qemu.wait(timeout=10)
        log.close()
    print(f"UART0 log: {out / 'uart0.log'}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--qemu", default="qemu-system-xtensa", help="Espressif qemu-system-xtensa binary")
    parser.add_argument("--out", type=Path, default=Path("/tmp/meshtastic-qemu"))
    parser.add_argument("--build-dir", type=Path, help="Reuse an existing simulation build directory")
    parser.add_argument("--app-bin", type=Path, help="Boot this app.bin instead of the simulation app")
    parser.add_argument("--script", type=Path, help="JSON list of {wait, keys, settle, shot} steps")
    parser.add_argument("--seconds", type=float, default=40, help="Boot time before the single default screenshot")
    parser.add_argument("--gdb", default="xtensa-esp32s3-elf-gdb", help="GDB used to deliver keys")
    parser.add_argument("--gdb-port", type=int, default=1234)
    parser.add_argument("--scale", type=int, default=3)
    parser.add_argument("--pty", action="store_true", help="Also expose UART0 as a pty for the Meshtastic CLI")
    run(parser.parse_args())


if __name__ == "__main__":
    main()
