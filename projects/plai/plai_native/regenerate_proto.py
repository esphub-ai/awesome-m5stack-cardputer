#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Optional maintainer regeneration; normal firmware builds need no protoc/pip.
Install nanopb==0.4.9.1, grpcio-tools==1.86.0, protobuf==7.36.2.
These are the generator versions used for the checked-in files.
"""
import hashlib
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

COMMIT = '6b1ded439633cd03d4af85b44231b91d1d106278'
SHA256 = 'dcca6b87b2c9d4b3dae5e3157d2475fa67fe3922d69f448a1132e88f49115109'

def main():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        blob = urllib.request.urlopen('https://codeload.github.com/meshtastic/protobufs/tar.gz/'+COMMIT).read()
        if hashlib.sha256(blob).hexdigest() != SHA256:
            raise ValueError('protobuf archive hash mismatch')
        archive = tmp/'source.tar.gz'
        archive.write_bytes(blob)
        with tarfile.open(archive) as tar:
            tar.extractall(tmp, filter='data')
        source = tmp/('protobufs-'+COMMIT)
        out = Path(__file__).resolve().parent/'proto'
        subprocess.run([sys.executable, '-m', 'nanopb.generator.nanopb_generator',
            '-I', '.', '-D', str(out), '-S', '.cpp',
            *[str(p.relative_to(source)) for p in sorted((source/'meshtastic').glob('*.proto'))]],
            cwd=source, check=True)
        (out/'LICENSE').write_bytes((source/'LICENSE').read_bytes())

if __name__ == '__main__': main()
