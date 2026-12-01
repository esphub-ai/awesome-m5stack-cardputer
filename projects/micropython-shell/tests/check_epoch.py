"""Compile actual pinned MicroPython timeutils with the production Unix epoch flag.
Usage: python tests/check_epoch.py /path/to/fetched/mp_engine-src
Only obj.h is stubbed: tests exercise the unmodified real conversion implementation.
"""
from pathlib import Path
import subprocess
import sys
import tempfile
engine = Path(sys.argv[1]).resolve()
project = Path(__file__).resolve().parents[1]
assert '#define MICROPY_EPOCH_IS_1970 (1)' in (project/'board/mpconfigboard.h').read_text()
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    (root/'py').mkdir()
    (root/'py/obj.h').write_text('''#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef unsigned long mp_uint_t;
typedef long mp_int_t;
typedef unsigned long mp_timestamp_t;
typedef void *mp_obj_t;
#define MICROPY_EPOCH_IS_1970 1
#define MICROPY_TIMESTAMP_IMPL 1
#define MICROPY_TIMESTAMP_IMPL_UINT 1
static inline mp_uint_t mp_obj_get_uint(mp_obj_t o) { return (mp_uint_t)o; }
static inline mp_obj_t mp_obj_new_int_from_uint(mp_uint_t o) { return (mp_obj_t)o; }
''')
    (root/'test.c').write_text('''#include <assert.h>
#include "shared/timeutils/timeutils.h"
int main(void) {
 timeutils_struct_time_t tm;
 timeutils_seconds_since_epoch_to_struct_time(0, &tm);
 assert(tm.tm_year == 1970 && tm.tm_mon == 1 && tm.tm_mday == 1);
 assert(timeutils_seconds_since_epoch(2000,1,1,0,0,0) == 946684800);
 assert(timeutils_seconds_since_epoch(2026,12,1,0,0,0) == 1796083200);
 timeutils_seconds_since_epoch_to_struct_time(1796083200, &tm);
 assert(tm.tm_year == 2026 && tm.tm_mon == 12 && tm.tm_mday == 1);
 assert(timeutils_mktime(2024,2,29,12,34,56) == 1709210096);
 assert(timeutils_seconds_since_epoch_from_nanoseconds_since_1970(1796083200000000000LL) == 1796083200);
 assert(timeutils_seconds_since_epoch_to_nanoseconds_since_1970(1796083200) == 1796083200000000000LL);
 assert(timeutils_nanoseconds_since_epoch_to_nanoseconds_since_1970(1796083200000000000LL) == 1796083200000000000LL);
}
''')
    subprocess.run(['cc', '-std=c99', '-Wall', '-Werror', '-I'+str(root), '-I'+str(engine), str(root/'test.c'), str(engine/'shared/timeutils/timeutils.c'), '-o', str(root/'test')], check=True)
    subprocess.run([str(root/'test')], check=True)
print('PASS actual timeutils: Unix epoch, RTC-style calendar roundtrip, leap-day, VFS ns conversions')
