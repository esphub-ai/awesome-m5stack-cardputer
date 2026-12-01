import gc
import vfs
from flashbdev import bdev, storage_error
storage_warning = storage_error

# Mount LittleFS explicitly. A corrupt/non-LittleFS volume is never formatted.
if bdev:
    try:
        vfs.mount(vfs.VfsLfs2(bdev), "/")
    except OSError as error:
        from flashbdev import completely_blank
        if completely_blank(bdev):
            vfs.VfsLfs2.mkfs(bdev)
            vfs.mount(vfs.VfsLfs2(bdev), "/")
        else:
            storage_warning = "Unknown/corrupt data preserved; use compatible LittleFS or SD"
            print("Shell storage unavailable:", storage_warning, error)

import os
from os import mkdir,rename,rmdir
import dev
import shell

def ls(path=None):
    ret=None
    if path:
        ret=os.listdir(path)
    else:
        ret=os.listdir()
    if path:
        if path[-1]!=os.sep:
            path+=os.sep
    for e in ret:
        if os.stat(path+e if path else e)[0]&0x4000:
            print("d "+e)
        else:
            print("  "+e)


def cd(path):
    os.chdir(path)

def cwd():
    print(os.getcwd())

def rm(path):
    os.remove(path)

def run(path):
    with open(path,"r") as f:
        exec(f.read())

def edit(path=None):
    shell._OpenEditor(path)

def batt():
    print(str(dev.batt_uv())+"V")

dev._Init()
shell._Init()
# Repeat diagnostics on the genuine on-device dupterm, not only pre-UI USB stdout.
if storage_warning:
    print("Storage unavailable; flash preserved:", storage_warning)

gc.collect()
