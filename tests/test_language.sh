#!/bin/sh
# Standalone configuration/i18n smoke test; does not require SDL or a device SDK.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/include" "$tmp/sd/.userdata/shared" "$tmp/sd/Backgrounds"
printf '#define SDCARD_PATH "%s/sd"\n' "$tmp" > "$tmp/include/platform.h"
cat > "$tmp/test.c" <<'SRC'
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "i18n.h"
int clamp(int x, int low, int high) { return x < low ? low : x > high ? high : x; }
double clampd(double x, double low, double high) { return x < low ? low : x > high ? high : x; }
static int font_loads, observed_size;
int font_callback(const char *path) { (void)path; font_loads++; observed_size = CFG_getFontSizePercent(); return 0; }
int main(int argc, char **argv) {
    assert(argc == 2);
    assert(!setenv("SHARED_USERDATA_PATH", argv[1], 1));
    char path[1024];
    snprintf(path, sizeof(path), "%s/minuisettings.txt", argv[1]);
    FILE *f = fopen(path, "w");
    assert(f);
    fputs("language=1\ndefaultView=2\n", f);
    fclose(f);
    CFG_init(NULL, NULL);
    assert(CFG_getLanguage() == 1);
    assert(CFG_getFontSizePercent() == 100);
    CFG_setFontSizePercent(115);
    assert(CFG_getFontSizePercent() == 120);
    CFG_setFontSizePercent(-1);
    assert(CFG_getFontSizePercent() == 80);
    CFG_setFontSizePercent(110);
    assert(CFG_getQuickResume());
    assert(!CFG_getSwitcherAllRecents());
    assert(!CFG_getSelectVolumeBrightness());
    CFG_setSelectVolumeBrightness(true);
    CFG_setSwitcherAllRecents(true);
    assert(!CFG_getAutoState());
    assert(CFG_getMenuLayout() == 0);
    CFG_setMenuLayout(3);
    assert(CFG_getMenuLayout() == 3);
    CFG_setQuickResume(false);
    CFG_setAutoState(true);
    assert(CFG_getDefaultView() == 2);
    assert(!strcmp(TR("hello", "bonjour"), "bonjour"));
    CFG_sync();
    CFG_init(NULL, NULL);
    assert(CFG_getLanguage() == 1);
    assert(CFG_getFontSizePercent() == 110);
    assert(!CFG_getQuickResume());
    assert(CFG_getSwitcherAllRecents());
    assert(CFG_getSelectVolumeBrightness());
    assert(CFG_getAutoState());
    assert(CFG_getMenuLayout() == 3);
    CFG_setMenuLayout(99); assert(CFG_getMenuLayout() == 0);
    CFG_setMenuLayout(3);
    CFG_setBackgroundFile("landscape.png");
    CFG_init(NULL, NULL);
    assert(!strcmp(CFG_getBackgroundFile(), "landscape.png"));
    CFG_setBackgroundFile("../bad.png");
    assert(!strcmp(CFG_getBackgroundFile(), "landscape.png"));
    CFG_setBackgroundFile("evil\nfont=1.png");
    assert(!strcmp(CFG_getBackgroundFile(), "landscape.png"));
    char bg[1024];
    assert(!CFG_getBackgroundPath(bg, sizeof(bg)));
    char sd[1024];
    snprintf(sd, sizeof(sd), "%s/../..", argv[1]);
    char file[1024];
    snprintf(file, sizeof(file), "%s/bg.png", sd);
    FILE *image = fopen(file, "w"); assert(image); fclose(image);
    assert(CFG_getBackgroundPath(bg, sizeof(bg)) && strstr(bg, "/bg.png"));
    snprintf(file, sizeof(file), "%s/Backgrounds/landscape.png", sd);
    image = fopen(file, "w"); assert(image); fclose(image);
    assert(CFG_getBackgroundPath(bg, sizeof(bg)) && strstr(bg, "/Backgrounds/landscape.png"));
    assert(!CFG_getBackgroundPath(bg, 4));
    CFG_setBackgroundFile("");
    assert(CFG_getBackgroundPath(bg, sizeof(bg)) && strstr(bg, "/bg.png"));
    CFG_setLanguage(0);
    CFG_sync();
    CFG_init(NULL, NULL);
    assert(CFG_getLanguage() == 0);
    assert(!strcmp(TR("hello", "bonjour"), "hello"));
    const char *expected[] = {"Apariencia", "Aspetto", "Megjelenés", "Aparência", "Вигляд", "Darstellung"};
    for (int i = 2; i <= 7; ++i) {
        CFG_setLanguage(i);
        assert(!strcmp(TR("Appearance", "Apparence"), expected[i - 2]));
        assert(!strcmp(TR("Not translated", "Non traduit"), "Not translated"));
        CFG_sync(); CFG_init(NULL, NULL);
        assert(CFG_getLanguage() == i);
    }
    CFG_setLanguage(42);
    assert(CFG_getLanguage() == 0);
    CFG_setFontSizePercent(120);
    CFG_sync();
    CFG_init(font_callback, NULL);
    assert(font_loads == 1 && observed_size == 120);
    CFG_setFontSizePercent(90);
    assert(font_loads == 2 && observed_size == 90);
    puts("Language persistence and fallback: OK");
    return 0;
}
SRC
${CC:-cc} -std=gnu99 -ffunction-sections -fdata-sections -DPLATFORM='"test"' \
    -I"$tmp/include" -I"$root/workspace/all/common" -c "$root/workspace/all/common/config.c" -o "$tmp/config.o"
${CC:-cc} -std=gnu99 -Wl,--gc-sections -I"$root/workspace/all/common" "$tmp/test.c" "$tmp/config.o" -o "$tmp/test"
"$tmp/test" "$tmp/sd/.userdata/shared"
# C++ users of i18n.h must link against the C configuration API.
cat > "$tmp/link.cpp" <<'SRC'
#include "i18n.h"
int main() { return CFG_getLanguage(); }
SRC
${CXX:-c++} -std=c++17 -Wl,--gc-sections -I"$root/workspace/all/common" "$tmp/link.cpp" "$tmp/config.o" -o "$tmp/link"
"$tmp/link"
