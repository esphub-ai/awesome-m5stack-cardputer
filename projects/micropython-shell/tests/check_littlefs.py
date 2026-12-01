"""Usage: python tests/check_littlefs.py /path/to/fetched/mp_engine-src"""
from pathlib import Path
import subprocess
import sys
import tempfile
source = Path(sys.argv[1]).resolve()/'lib/littlefs'
with tempfile.TemporaryDirectory() as directory:
    binary = Path(directory)/'littlefs-test'
    subprocess.run(['cc', '-std=c99', '-Wall', '-Werror', '-DLFS2_NO_DEBUG', '-DLFS2_NO_WARN', '-DLFS2_NO_ERROR', '-I'+str(source), str(Path(__file__).with_suffix('.c')), str(source/'lfs2.c'), str(source/'lfs2_util.c'), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
