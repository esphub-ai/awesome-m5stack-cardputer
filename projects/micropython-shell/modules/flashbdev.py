# SPDX-License-Identifier: MIT
# Never use a guessed offset or the stock unallocated-tail fallback.
from esp32 import Partition
import esp


def select_data():
    found = Partition.find(Partition.TYPE_DATA, subtype=0x83, label="data")
    if len(found) != 1:
        raise OSError("Expected one app-owned LittleFS data partition")
    part = found[0]
    typ, sub, address, size, label, encrypted = part.info()
    if typ != 1 or sub != 0x83 or label != "data" or encrypted:
        raise OSError("Unsupported data partition type/encryption")
    if address % 4096 or size < 8192 or size % 4096 or address + size != esp.flash_size():
        raise OSError("Data partition is not an aligned physical-flash tail")
    # Validate against every runtime partition, including differing Launcher/App layouts.
    for kind in (Partition.TYPE_APP, Partition.TYPE_DATA):
        for other in Partition.find(kind):
            ot, os, oa, oz, ol, oe = other.info()
            if ol == label and oa == address and oz == size:
                continue
            if oa < address + size and address < oa + oz:
                raise OSError("Data partition overlaps another partition")
    return part


def completely_blank(part):
    # Inspect the ENTIRE partition, not merely the superblock or first page.
    buf = bytearray(4096)
    for block in range(part.info()[3] // 4096):
        part.readblocks(block, buf)
        for byte in buf:
            if byte != 255:
                return False
    return True

storage_error = None
try:
    bdev = select_data()
except OSError as error:
    storage_error = str(error)
    print("Shell storage unavailable; flash preserved:", error)
    bdev = None
