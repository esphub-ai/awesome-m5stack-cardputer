"""Execute the real frozen boot overlay with host mocks, never real flash."""
from pathlib import Path
import runpy
import sys
import types
import unittest

BOOT = Path(__file__).resolve().parents[1]/'modules/_boot.py'

class BootSafety(unittest.TestCase):
    def exercise(self, mode):
        calls = []
        class Lfs:
            def __init__(self, block):
                calls.append('open')
                if mode != 'compatible' and 'format' not in calls:
                    raise OSError('unrecognized volume')
            @staticmethod
            def mkfs(block):
                calls.append('format')
        def blank(block):
            calls.append('full_blank_check')
            return mode == 'blank'
        saved = {name: sys.modules.get(name) for name in ('vfs', 'flashbdev', 'dev', 'shell')}
        sys.modules['vfs'] = types.SimpleNamespace(VfsLfs2=Lfs, mount=lambda volume, path: calls.append('mount'))
        sys.modules['flashbdev'] = types.SimpleNamespace(bdev=object() if mode != 'missing' else None, storage_error='missing' if mode == 'missing' else None, completely_blank=blank)
        sys.modules['dev'] = types.SimpleNamespace(_Init=lambda: calls.append('dev_init'))
        sys.modules['shell'] = types.SimpleNamespace(_Init=lambda: calls.append('shell_init'))
        try:
            runpy.run_path(str(BOOT))
        finally:
            for name, value in saved.items():
                if value is None:
                    sys.modules.pop(name, None)
                else:
                    sys.modules[name] = value
        return calls
    def test_compatible_mount_never_formats(self):
        self.assertEqual(self.exercise('compatible'), ['open', 'mount', 'dev_init', 'shell_init'])
    def test_corrupt_existing_bytes_never_formatted(self):
        self.assertEqual(self.exercise('corrupt'), ['open', 'full_blank_check', 'dev_init', 'shell_init'])
    def test_only_proven_blank_initialized(self):
        self.assertEqual(self.exercise('blank'), ['open', 'full_blank_check', 'format', 'open', 'mount', 'dev_init', 'shell_init'])
    def test_missing_storage_still_runs_real_display_shell(self):
        self.assertEqual(self.exercise('missing'), ['dev_init', 'shell_init'])

if __name__ == '__main__':
    unittest.main()
