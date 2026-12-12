#!/bin/sh
# Test real keymon adjustment code and tap suppression without SDL/device SDKs.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/keymon_test.c" <<'SRC'
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define main keymon_main
#include KEYMON_SOURCE
#undef main
static int brightness = 4, volume = 8, temperature = 20;
int GetBrightness(void) { return brightness; }
int GetVolume(void) { return volume; }
int GetColortemp(void) { return temperature; }
void SetBrightness(int x) { brightness = x; }
void SetVolume(int x) { volume = x; }
void SetColortemp(int x) { temperature = x; }
static void configure(const char *dir, int value) {
    char path[1024]; snprintf(path, sizeof(path), "%s/minuisettings.txt", dir);
    FILE *f = fopen(path, "w"); assert(f); fprintf(f, "selectVolumeBrightness=%d\n", value); fclose(f);
}
int main(int argc, char **argv) {
    assert(argc == 2); assert(!setenv("SHARED_USERDATA_PATH", argv[1], 1));
    adjust_up(0, 1); assert(temperature == 21 && brightness == 4 && volume == 8);
    configure(argv[1], 1);
    adjust_up(0, 1); assert(brightness == 5 && temperature == 21 && volume == 8);
    adjust_down(0, 1); assert(brightness == 4 && volume == 8);
    adjust_up(0, 0); assert(volume == 9 && brightness == 4);
    adjust_down(1, 0); assert(brightness == 3);
    brightness = 10; adjust_up(0, 1); assert(brightness == 10 && volume == 9);
    brightness = 0; adjust_down(0, 1); assert(brightness == 0 && volume == 9);
    configure(argv[1], 0);
    adjust_down(0, 1); assert(temperature == 20 && brightness == 0);
    puts("Brightness keymon routing and persistence: OK");
}
SRC
${CC:-cc} -std=gnu11 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -I"$root/workspace/all/common" -I"$root/workspace/h700/libmsettings" \
    -DKEYMON_SOURCE="\"$root/workspace/h700/keymon/keymon.c\"" "$tmp/keymon_test.c" -o "$tmp/keymon_test"
"$tmp/keymon_test" "$tmp"
for platform in h700 tg5040 tg5050; do
    ${CC:-cc} -std=gnu11 -fsyntax-only -I"$root/workspace/all/common" \
        -I"$root/workspace/$platform/libmsettings" "$root/workspace/$platform/keymon/keymon.c"
done
cat > "$tmp/tap.c" <<'SRC'
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define BTN_MENU 1
#define BTN_SELECT 2
#define BTN_MOD_BRIGHTNESS BTN_MENU
#define BTN_MOD_COLORTEMP BTN_SELECT
#define BTN_MOD_PLUS 4
#define BTN_MOD_MINUS 8
static int pressed, just, released, enabled;
static int PAD_isPressed(int b) { return pressed & b; }
static int PAD_justPressed(int b) { return just & b; }
static int PAD_justReleased(int b) { return released & b; }
static int CFG_getSelectVolumeBrightness(void) { return enabled; }
SRC
sed -n '/^int PAD_tappedBtn(int btn, uint32_t now)/,/^int PAD_tappedMenu(uint32_t now)/{ /^int PAD_tappedMenu(uint32_t now)/!p; }' "$root/workspace/all/common/api.c" >> "$tmp/tap.c"
cat >> "$tmp/tap.c" <<'SRC'
int main(void) {
    enabled = 1; pressed = just = BTN_SELECT; assert(!PAD_tappedBtn(BTN_SELECT, 10));
    pressed = BTN_SELECT | BTN_MOD_PLUS; just = BTN_MOD_PLUS; assert(!PAD_tappedBtn(BTN_SELECT, 30));
    pressed = just = 0; released = BTN_SELECT; assert(!PAD_tappedBtn(BTN_SELECT, 50));
    released = 0; pressed = just = BTN_SELECT; assert(!PAD_tappedBtn(BTN_SELECT, 100));
    pressed = just = 0; released = BTN_SELECT; assert(PAD_tappedBtn(BTN_SELECT, 150));
    puts("Select tap suppression: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra -Werror "$tmp/tap.c" -o "$tmp/tap"
"$tmp/tap"
