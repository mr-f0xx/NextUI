#!/bin/sh
# Exercise the actual state reader, including truncated and failed loads.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root/workspace/all/minarch/ma_saves.c" "$tmp/test.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
reader = s[s.index('#define RASTATE_HEADER_SIZE'):s.index('int State_write(void)')]
with open(sys.argv[2], 'w') as f:
    f.write(r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#define MAX_PATH 512
#define AUTO_RESUME_SLOT 9
#define NOTIFICATION_ACHIEVEMENT 1
#define TR(en,fr) (en)
#define LOG_info(...) ((void)0)
#define LOG_error(...) ((void)0)
int state_slot = 9, fast_forward = 1, unserialize_calls = 0;
size_t size(void) { return 32; }
bool unserialize(void *p, size_t n) { (void)p; assert(n == 32); unserialize_calls++; return true; }
struct { size_t (*serialize_size)(void); bool (*unserialize)(void *, size_t); } core = {size, unserialize};
int RA_isHardcoreModeActive(void) { return 0; }
void Notification_push(int a, const char *b, void *c) { (void)a; (void)b; (void)c; }
void State_getPath(char *p) { strcpy(p, "state"); }
#ifdef HAS_SRM
typedef FILE rzipstream_t;
#define RETRO_VFS_FILE_ACCESS_READ 1
rzipstream_t *rzipstream_open(const char *p, int mode) { (void)mode; return fopen(p, "rb"); }
int64_t rzipstream_read(rzipstream_t *f, void *p, size_t n) { return (int64_t)fread(p, 1, n, f); }
void rzipstream_rewind(rzipstream_t *f) { rewind(f); }
void rzipstream_close(rzipstream_t *f) { fclose(f); }
#endif
''')
    f.write(reader)
    f.write(r'''
int main(void) {
    char data[32]; memset(data, 'x', sizeof(data));
    FILE *f = fopen("state", "wb"); assert(f); assert(fwrite(data, 1, 20, f) == 20); fclose(f);
    assert(!State_read()); assert(unserialize_calls == 0 && fast_forward == 1);
    f = fopen("state", "wb"); assert(f); assert(fwrite(data, 1, 32, f) == 32); fclose(f);
    assert(State_read()); assert(unserialize_calls == 1 && fast_forward == 1);
    puts("State reader integrity: OK");
}
''')
PY
${CC:-cc} -std=gnu99 -Wall -Wextra "$tmp/test.c" -o "$tmp/test"
(cd "$tmp" && ./test)
${CC:-cc} -std=gnu99 -Wall -Wextra -DHAS_SRM "$tmp/test.c" -o "$tmp/test_srm"
(cd "$tmp" && ./test_srm)
