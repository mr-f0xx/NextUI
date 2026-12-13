#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
# Exercise the real font loading path with a fake SDL_ttf implementation.
cat > "$tmp/test.c" <<'SRC'
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define FONT_LARGE 16
#define FONT_MEDIUM 14
#define FONT_SMALL 12
#define FONT_TINY 10
#define FONT_MICRO 7
#define SCALE1(x) (x)
#define LOG_error(...) ((void)0)
#define LOG_warn(...) ((void)0)
typedef struct { int size; } TTF_Font;
static struct { TTF_Font *large, *medium, *small, *tiny, *micro; } font;
static int percent=100, language=0, calls, failed_at=-1, missing_glyph;
static int CFG_getFontSizePercent(void) { return percent; }
static int CFG_getLanguage(void) { return language; }
static int CFG_getFontStyle(void) { return 0; }
static int TTF_WasInit(void) { return 1; }
static int TTF_Init(void) { return 0; }
static TTF_Font *TTF_OpenFont(const char *path, int size) { (void)path; if (calls++ == failed_at) return NULL; TTF_Font *f = malloc(sizeof(*f)); f->size=size; return f; }
static void TTF_CloseFont(TTF_Font *f) { free(f); }
static void TTF_SetFontStyle(TTF_Font *f, int s) { (void)f; (void)s; }
static int TTF_GlyphIsProvided(TTF_Font *f, uint16_t c) { (void)f; (void)c; return !missing_glyph; }
SRC
sed -n '/^static int GFX_fontSupportsLanguage(/,/^int GFX_updateColors(void)/{ /^int GFX_updateColors(void)/!p; }' "$root/workspace/all/common/api.c" >> "$tmp/test.c"
cat >> "$tmp/test.c" <<'SRC'
int main(void) {
    assert(!GFX_loadSystemFont("good"));
    assert(font.large->size == 16 && font.micro->size == 7);
    percent=120; assert(!GFX_loadSystemFont("good"));
    assert(font.large->size == 19 && font.small->size == 14);
    TTF_Font *old=font.large; failed_at=calls+2;
    assert(GFX_loadSystemFont("broken") != 0 && font.large == old);
    failed_at=-1; language=6; missing_glyph=1;
    assert(GFX_loadSystemFont("missing") != 0 && font.large == old);
    missing_glyph=0; assert(!GFX_loadSystemFont("supported"));
    TTF_CloseFont(font.large); TTF_CloseFont(font.medium); TTF_CloseFont(font.small); TTF_CloseFont(font.tiny); TTF_CloseFont(font.micro);
    puts("Font loading, size and language fallback: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra -Werror "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
python3 - "$root" <<'PY'
import os, sys
from pathlib import Path
root = Path(sys.argv[1]) / 'skeleton/SYSTEM/res'
names = ['BungeeInline-Regular', 'Righteous-Regular', 'Fredoka', 'Comfortaa', 'Silkscreen-Regular', 'PixelifySans', 'Micro5-Regular', 'Orbitron', 'Cabin', 'JetBrainsMono', 'AtkinsonHyperlegible-Regular']
for name in names:
    data = (root / (name + '.ttf')).read_bytes()
    assert len(data) > 10000 and data[:4] in (b'\0\1\0\0', b'OTTO', b'ttcf'), name
assert len(list((root / 'font-licenses').glob('*-OFL.txt'))) == len(names)
print('Bundled font files and licenses: OK')
PY
