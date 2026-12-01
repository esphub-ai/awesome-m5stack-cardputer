// Host-only RAM flash test against actual pinned MicroPython LittleFS2.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lfs2.h"
#define BLOCK 4096
#define COUNT 64
static unsigned char medium[BLOCK * COUNT], snapshot[BLOCK * COUNT];
static unsigned writes, erases;
static int read_block(const struct lfs2_config *c, lfs2_block_t b, lfs2_off_t o, void *p, lfs2_size_t n) {
    assert(b < COUNT && o <= BLOCK && n <= BLOCK-o);
    memcpy(p, medium+b*BLOCK+o, n); return 0;
}
static int prog_block(const struct lfs2_config *c, lfs2_block_t b, lfs2_off_t o, const void *p, lfs2_size_t n) {
    assert(b < COUNT && o <= BLOCK && n <= BLOCK-o); writes++;
    const unsigned char *src=p;
    for(unsigned i=0; i<n; i++) { assert((medium[b*BLOCK+o+i] & src[i]) == src[i]); medium[b*BLOCK+o+i]=src[i]; }
    return 0;
}
static int erase_block(const struct lfs2_config *c, lfs2_block_t b) {
    assert(b < COUNT); erases++; memset(medium+b*BLOCK, 255, BLOCK); return 0;
}
static int sync_block(const struct lfs2_config *c) { return 0; }
int main(void) {
    struct lfs2_config config = {.read=read_block, .prog=prog_block, .erase=erase_block, .sync=sync_block,
        .read_size=32, .prog_size=32, .block_size=BLOCK, .block_count=COUNT,
        .block_cycles=100, .cache_size=128, .lookahead_size=32};
    lfs2_t fs;
    memset(medium, 0x5a, sizeof medium); memcpy(snapshot, medium, sizeof medium);
    assert(lfs2_mount(&fs, &config) != 0);
    assert(writes==0 && erases==0 && memcmp(snapshot, medium, sizeof medium)==0);
    memset(medium, 255, sizeof medium);
    assert(lfs2_format(&fs, &config)==0); assert(lfs2_mount(&fs, &config)==0);
    lfs2_file_t file;
    const char contents[]="print('real Shell editor storage')\n";
    assert(lfs2_file_open(&fs, &file, "editor-test.py", LFS2_O_WRONLY|LFS2_O_CREAT)==0);
    assert(lfs2_file_write(&fs, &file, contents, sizeof(contents))==sizeof(contents));
    assert(lfs2_file_close(&fs, &file)==0); assert(lfs2_unmount(&fs)==0);
    writes=erases=0; memcpy(snapshot, medium, sizeof medium);
    assert(lfs2_mount(&fs, &config)==0);
    assert(writes==0 && erases==0 && memcmp(snapshot, medium, sizeof medium)==0);
    char readback[sizeof(contents)];
    assert(lfs2_file_open(&fs, &file, "editor-test.py", LFS2_O_RDONLY)==0);
    assert(lfs2_file_read(&fs, &file, readback, sizeof readback)==sizeof readback);
    assert(memcmp(readback, contents, sizeof contents)==0);
    assert(lfs2_file_close(&fs, &file)==0); assert(lfs2_unmount(&fs)==0);
    puts("PASS actual LittleFS2: corrupt mount does not write; format blank RAM; editor-style file write/remount/read; bounds asserted");
}
