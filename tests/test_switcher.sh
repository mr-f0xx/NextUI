#!/bin/sh
# Exercise the real switcher filtering function without SDL/device headers.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/test.c" <<'SRC'
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
typedef struct { int count; void **items; } Array;
typedef struct { int available, resumable; } Recent;
typedef Recent Entry;
static Array *recents, *switcherRecents;
static int switcher_selected, can_resume, all;
static Array *Array_new(void) { Array *a = calloc(1, sizeof(*a)); a->items = calloc(24, sizeof(void*)); return a; }
static void Array_free(Array *a) { free(a->items); free(a); }
static void Array_push(Array *a, void *p) { a->items[a->count++] = p; }
static Entry *entryFromRecent(Recent *r) { if (!r->available) return NULL; Entry *e = malloc(sizeof(*e)); *e = *r; return e; }
static void Entry_free(Entry *e) { free(e); }
static void readyResume(Entry *e) { can_resume = e->resumable; }
static int CFG_getSwitcherAllRecents(void) { return all; }
SRC
sed -n '/^static void buildSwitcherRecents(void)/,/^static void switcherArtPath/{ /^static void switcherArtPath/!p; }' "$root/workspace/all/nextui/nextui.c" >> "$tmp/test.c"
cat >> "$tmp/test.c" <<'SRC'
int main(void) {
    Recent a = {1, 0}, b = {1, 1}, c = {0, 1}, d = {1, 1};
    recents = Array_new(); Array_push(recents, &a); Array_push(recents, &b); Array_push(recents, &c); Array_push(recents, &d);
    buildSwitcherRecents();
    assert(switcherRecents->count == 2 && switcherRecents->items[0] == &b && switcherRecents->items[1] == &d);
    assert(recents->count == 4);
    all = 1; buildSwitcherRecents();
    assert(switcherRecents->count == 3 && switcherRecents->items[0] == &a && switcherRecents->items[1] == &b);
    b.resumable = d.resumable = 0; all = 0; switcher_selected = 2; buildSwitcherRecents();
    assert(!switcherRecents->count && !switcher_selected && recents->count == 4);
    Array_free(switcherRecents); Array_free(recents);
    puts("Game Switcher filtering: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra -Werror "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
# Exercise publication with the real state-path and marker routines.
cat > "$tmp/publish.c" <<'SRC'
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#define MAX_PATH 512
#define AUTO_RESUME_SLOT 9
static struct { char minui_dir[MAX_PATH], slot_path[MAX_PATH]; } menu;
static struct { char name[64]; } game;
static int state_slot;
static void State_getPath(char *p) { sprintf(p, "%s/state.%d", menu.minui_dir, state_slot); }
static void putInt(char *p, int i) { FILE *f = fopen(p, "w"); assert(f); fprintf(f, "%d", i); fclose(f); }
SRC
sed -n '/^static int Menu_publishStatePath(int slot)/,/^int skip_auto_state_on_quit/{ /^int skip_auto_state_on_quit/!p; }' "$root/workspace/all/minarch/ma_menu.c" >> "$tmp/publish.c"
cat >> "$tmp/publish.c" <<'SRC'
int main(int argc, char **argv) {
    assert(argc == 2);
    snprintf(menu.minui_dir, sizeof(menu.minui_dir), "%s", argv[1]);
    snprintf(menu.slot_path, sizeof(menu.slot_path), "%s/slot", argv[1]);
    strcpy(game.name, "game.rom"); state_slot = 4;
    assert(Menu_publishAutoState() && state_slot == 4);
    char path[MAX_PATH], contents[MAX_PATH] = {0};
    snprintf(path, sizeof(path), "%s/game.rom.9.statepath", argv[1]);
    FILE *f = fopen(path, "r"); assert(f); assert(fgets(contents, sizeof(contents), f)); fclose(f);
    assert(strstr(contents, "/state.9"));
    f = fopen(menu.slot_path, "r"); assert(f); int slot = -1; assert(fscanf(f, "%d", &slot) == 1 && slot == 9); fclose(f);
    puts("Automatic resume metadata: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra "$tmp/publish.c" -o "$tmp/publish"
"$tmp/publish" "$tmp"
