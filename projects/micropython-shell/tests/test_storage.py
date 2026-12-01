"""Host-only policy tests; do not imply ESP32 flash or LittleFS acceptance."""
import importlib.util
from pathlib import Path
import sys
import types
import unittest

MODULE = Path(__file__).resolve().parents[1] / 'modules/flashbdev.py'

class Partition:
    TYPE_APP = 0
    TYPE_DATA = 1
    parts = []
    def __init__(self, address=0x600000, size=0x200000, label='data', subtype=0x83, kind=1, data=None):
        self.values = (kind, subtype, address, size, label, False)
        self.data = data
        self.reads = []
    @classmethod
    def find(cls, kind, subtype=None, label=None):
        return [p for p in cls.parts if p.values[0] == kind and (subtype is None or p.values[1] == subtype) and (label is None or p.values[4] == label)]
    def info(self):
        return self.values
    def readblocks(self, index, buf):
        self.reads.append(index)
        buf[:] = b'\xff' * len(buf)
        if self.data is not None and index == self.data[0]:
            buf[self.data[1]] = 0


def load(parts):
    Partition.parts = parts
    sys.modules['esp32'] = types.SimpleNamespace(Partition=Partition)
    sys.modules['esp'] = types.SimpleNamespace(flash_size=lambda: 0x800000)
    spec = importlib.util.spec_from_file_location('flashbdev_test', MODULE)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

class StorageSafety(unittest.TestCase):
    def test_new_and_old_app_offsets(self):
        for app_address in (0x200000, 0x220000):
            app = Partition(app_address, 0x400000, 'app', 0, 0)
            tail = Partition(app_address + 0x400000, 0x800000 - app_address - 0x400000)
            self.assertIs(load([app, tail]).bdev, tail)
    def test_missing_wrong_subtype_and_non_tail(self):
        for parts in ([], [Partition(subtype=0x81)], [Partition(size=0x100000)]):
            self.assertIsNone(load(parts).bdev)
    def test_overlapping_app(self):
        self.assertIsNone(load([Partition(), Partition(0x500000, 0x200000, 'app', 0, 0)]).bdev)
    def test_alignment_and_minimum(self):
        for p in (Partition(0x600001, 0x1fffff), Partition(0x7ff000, 4096)):
            self.assertIsNone(load([p]).bdev)
    def test_blank_checks_every_byte_through_last_page(self):
        p = Partition()
        mod = load([p])
        self.assertTrue(mod.completely_blank(p))
        self.assertEqual(p.reads, list(range(512)))
    def test_nonblank_final_byte_rejected(self):
        p = Partition(data=(511, 4095))
        self.assertFalse(load([p]).completely_blank(p))
    def test_no_synthetic_or_formatting_selection(self):
        text = MODULE.read_text()
        self.assertNotIn('mkfs', text)
        self.assertNotIn('writeblocks', text)
        self.assertNotIn('register_external', text)

if __name__ == '__main__':
    unittest.main()
