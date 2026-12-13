#!/bin/sh
# Isolated tests against the real save, latest-slot and resume functions.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
# Resume and rewind setup must follow the first emulated frame.
python3 - "$root/workspace/all/minarch/minarch.c" <<'PYORDER'
import sys
s = open(sys.argv[1]).read()
loop = s[s.index('int first_frame = 1;'):]
assert loop.index('run_frame();') < loop.index('State_resume();') < loop.index('Rewind_init(')
PYORDER
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root/workspace/all/minarch/ma_saves.c" "$tmp/test.c" <<'PY'
import sys
s = open(sys.argv[1], encoding='utf-8').read()
start = s.index('int State_write(void)')
with open(sys.argv[2], 'w', encoding='utf-8') as f:
    f.write(r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#define AUTO_RESUME_SLOT 9
#define MAX_PATH 512
#define TR(en,fr) (en)
#define LOG_info(...) ((void)0)
#define LOG_warn(...) ((void)0)
#define NOTIFICATION_ACHIEVEMENT 1
#define RESUME_SLOT_PATH "resume_slot"
int state_slot = 0, fast_forward = 1, hardcore = 0, auto_state = 1;
int serial_ok = 1, read_slot = -1, rewind_count = 0, restored_disc = -1;
int skip_auto_state_on_quit = 0, read_ok = 1, reset_count = 0;
void reset(void) { reset_count++; }
#ifdef HAS_SRM
#define STATE_FORMAT_SRM 1
#define STATE_FORMAT_SRM_EXTRADOT 2
int test_format = STATE_FORMAT_SRM;
int CFG_getStateFormat(void) { return test_format; }
int write_file(const char *p, const void *data, size_t n) {
    FILE *f = fopen(p, "wb"); if (!f) return 0;
    int ok = fwrite(data, 1, n, f) == n; if (fclose(f)) ok = 0; return ok;
}
int rzipstream_write_file(const char *p, const void *data, size_t n) { return write_file(p, data, n); }
int filestream_write_file(const char *p, const void *data, size_t n) { return write_file(p, data, n); }
#endif
char dir[384];
size_t sz(void) { return 32; }
bool serialize(void *state, size_t n) { memset(state, 'N', n); return serial_ok; }
struct { size_t (*serialize_size)(void); bool (*serialize)(void *, size_t); void (*reset)(void); } core = {sz, serialize, reset};
int RA_isHardcoreModeActive(void) { return hardcore; }
void Notification_push(int t, const char *s, void *i) { (void)t; (void)s; (void)i; }
void State_getPath(char *p) { snprintf(p, MAX_PATH, "%s/state%d", dir, state_slot); }
int State_read(void) { read_slot = state_slot; return read_ok; }
int CFG_getAutoState(void) { return auto_state; }
void Menu_restoreDiscForSlot(int slot) { restored_disc = slot; }
void Rewind_on_state_change(void) { rewind_count++; }
int exists(char *p) { return access(p, F_OK) == 0; }
int getInt(char *p) { FILE *f = fopen(p, "r"); int n = -1; assert(f); assert(fscanf(f, "%d", &n) == 1); fclose(f); return n; }
''')
    f.write(s[start:])
    f.write(r'''
static void settime(int slot, long sec, long ns) {
    char p[MAX_PATH]; state_slot = slot; State_getPath(p);
    struct timespec ts[2] = {{sec, ns}, {sec, ns}};
    assert(utimensat(AT_FDCWD, p, ts, 0) == 0);
}
static void setresume(int slot) {
    FILE *f = fopen(RESUME_SLOT_PATH, "w"); assert(f); fprintf(f, "%d", slot); fclose(f);
}
int main(int argc, char **argv) {
    assert(argc == 2); snprintf(dir, sizeof(dir), "%s", argv[1]);
    state_slot = 0; assert(State_write());
    assert(fast_forward == 1);
    serial_ok = 0; assert(!State_write());
    char p[MAX_PATH], buf[32]; State_getPath(p);
    FILE *f = fopen(p, "rb"); assert(f); assert(fread(buf, 1, sizeof(buf), f) == sizeof(buf)); fclose(f); assert(buf[0] == 'N');
    serial_ok = 1; state_slot = 4; assert(State_write());
    state_slot = 3; assert(State_autosave()); assert(state_slot == 3);
    settime(0, 100, 400); settime(4, 100, 900); settime(9, 100, 800);
    assert(State_findLatest() == 4); assert(state_slot == 9);
    setresume(8); State_resume(); assert(read_slot == 4 && restored_disc == 4 && rewind_count == 1);
    setresume(0); State_resume(); assert(read_slot == 0); /* explicit choice wins */
    read_ok = 0; setresume(8); State_resume(); assert(reset_count == 1 && skip_auto_state_on_quit);
    read_slot = -1; hardcore = 1; setresume(8); State_resume(); assert(read_slot == -1);
    assert(!State_autosave());
    puts("Automatic state selection and atomic saves: OK");
}
''')
PY
# utimensat and AT_FDCWD
sed -i '/#include <assert.h>/a #include <fcntl.h>' "$tmp/test.c"
${CC:-cc} -std=gnu99 -Wall -Wextra "$tmp/test.c" -o "$tmp/test"
(cd "$tmp" && ./test "$tmp")
${CC:-cc} -std=gnu99 -Wall -Wextra -DHAS_SRM "$tmp/test.c" -o "$tmp/test_srm"
(cd "$tmp" && ./test_srm "$tmp")
