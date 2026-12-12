#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root/workspace/all/minarch/ma_menu.c" "$tmp/test.c" <<'PY'
import sys
s = open(sys.argv[1], encoding='utf-8').read()
a = s.index('int Menu_saveAutoState(void)')
b = s.index('\nvoid Menu_afterSleep()', a)
with open(sys.argv[2], 'w', encoding='utf-8') as f:
    f.write(r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define MAX_PATH 512
#define AUTO_RESUME_SLOT 9
#define SDCARD_PATH "/test-sd"
#define AUTO_RESUME_PATH "marker"
struct { int total_discs, disc; char base_path[512], minui_dir[512]; char *disc_paths[9]; } menu;
struct { char path[512], name[256]; } game;
int save_ok = 1, quick = 1, switched = 0;
int State_autosave(void) { return save_ok; }
int CFG_getQuickResume(void) { return quick; }
void SRAM_write(void) {} void RTC_write(void) {}
int prefixMatch(char *a, const char *b) { return strncmp(a, b, strlen(a)) == 0; }
int exactMatch(const char *a, const char *b) { return strcmp(a,b) == 0; }
int exists(char *p) { (void)p; return 1; }
void putFile(char *path, char *value) { FILE *f = fopen(path,"w"); assert(f); fputs(value,f); fclose(f); }
void getFile(char *path, char *buf, size_t size) { FILE *f = fopen(path,"r"); assert(f); size_t n = fread(buf,1,size-1,f); buf[n]=0; fclose(f); }
void Game_changeDisc(char *path) { switched++; strcpy(game.path,path); }
''')
    f.write(s[a:b])
    f.write(r'''
int main(void) {
    strcpy(game.path,"/test-sd/Roms/game.rom"); strcpy(game.name,"game.rom");
    quick=0; Menu_beforeSleep(); assert(access(AUTO_RESUME_PATH,F_OK) != 0);
    quick=1; Menu_beforeSleep(); assert(access(AUTO_RESUME_PATH,F_OK) == 0);
    save_ok=0; Menu_beforeSleep(); assert(access(AUTO_RESUME_PATH,F_OK) != 0);
    save_ok=1; quick=0; Menu_prepareForRestart(); assert(access(AUTO_RESUME_PATH,F_OK) == 0);
    unlink(AUTO_RESUME_PATH);
    strcpy(menu.base_path,"/test-sd/Roms/"); strcpy(menu.minui_dir,".");
    menu.total_discs=2; menu.disc_paths[0]="/test-sd/Roms/disc1"; menu.disc_paths[1]="/test-sd/Roms/disc2";
    strcpy(game.path,menu.disc_paths[1]); assert(Menu_saveAutoState());
    strcpy(game.path,menu.disc_paths[0]); Menu_restoreDiscForSlot(9);
    assert(switched == 1 && menu.disc == 1 && !strcmp(game.path,menu.disc_paths[1]));
    putFile("./game.rom.9.txt", "../../untrusted");
    Menu_restoreDiscForSlot(9); assert(switched == 1);
    puts("Quick resume policy and disc metadata: OK");
}
''')
PY
${CC:-cc} -std=gnu99 -Wall -Wextra "$tmp/test.c" -o "$tmp/test"
(cd "$tmp" && ./test)
