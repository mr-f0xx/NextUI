#!/bin/sh
# Exercise the real truncation function with a deterministic UTF-8 text measurer.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root/workspace/all/common/api.c" "$tmp/test.c" <<'PY'
import sys
source = open(sys.argv[1], encoding='utf-8').read()
start = source.index('int GFX_truncateText(')
end = source.index('\nint GFX_getTextHeight(', start)
function = source[start:end]
with open(sys.argv[2], 'w', encoding='utf-8') as out:
    out.write('''#include <assert.h>
#include <stddef.h>
#include <string.h>
typedef int TTF_Font;
int TTF_SizeUTF8(TTF_Font *font, const char *s, int *w, int *h) {
    (void)font; (void)h;
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        if ((*p & 0xc0) == 0x80) continue;
        ++n;
    }
    if (w) *w = n;
    return 0;
}
''')
    out.write(function)
    out.write('''
int main(void) {
    char out[64];
    assert(GFX_truncateText(0, "été", out, 4, 0) == 3);
    assert(!strcmp(out, "été"));
    GFX_truncateText(0, "éééééé", out, 5, 0);
    assert(!strcmp(out, "éé..."));
    assert(strlen(out) <= strlen("éééééé"));
    GFX_truncateText(0, "é", out, 0, 0);
    assert(!strcmp(out, ""));
    GFX_truncateText(0, "abc", out, 0, 0);
    assert(!strcmp(out, ""));
    return 0;
}
''')
PY
${CC:-cc} -std=gnu99 -Wall -Wextra "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
echo 'UTF-8 truncation: OK'
