#!/bin/sh
# Real SDL/SDL_ttf pixel smoke test. Requires SDL2 and SDL2_ttf development
# files. Set SDL_CFLAGS/SDL_LIBS to use a non-system installation.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
if [ -z "${SDL_CFLAGS:-}" ] || [ -z "${SDL_LIBS:-}" ]; then
    if ! command -v pkg-config >/dev/null 2>&1 || ! pkg-config --exists sdl2 SDL2_ttf SDL2_image; then
        echo "SKIP: SDL2, SDL2_ttf and SDL2_image development files are unavailable"
        exit 0
    fi
    SDL_CFLAGS=$(pkg-config --cflags sdl2 SDL2_ttf SDL2_image)
    SDL_LIBS=$(pkg-config --libs sdl2 SDL2_ttf SDL2_image)
fi
python3 - "$root" "$tmp/test.c" <<'PY'
import pathlib, sys
root = pathlib.Path(sys.argv[1])
test = (root/'tests/test_redesigned_menu.sh').read_text()
c = test.split("<<'SRC'\n", 1)[1].split('\nSRC\n', 1)[0]
c = c.replace('#include <string.h>', '#include <string.h>\n#include "SDL.h"\n#include "SDL_ttf.h"\n#include "SDL_image.h"')
c = c.replace('#define SDL_BLENDMODE_BLEND 1\n', '')
c = c.replace('typedef struct { unsigned char r,g,b,a; } SDL_Color;\ntypedef struct { int x,y,w,h; } SDL_Rect;\ntypedef struct { int w,h; void *format; } SDL_Surface;\n', '')
c = c.replace('static SDL_Surface surface = {640, 480, 0}, *screen = &surface;', 'static SDL_Surface *screen;')
c = c.replace('static struct { void *large; } font;', 'static struct { TTF_Font *large; } font;')
c = c.replace('static void *fontMutex;', 'static SDL_mutex *fontMutex;')
a = c.index('static int SDL_MapRGB(')
b = c.index('static void GFX_blitButtonGroup', a)
c = c[:a] + c[b:]
src = (root/'workspace/all/nextui/nextui.c').read_text()
c += '\n' + src[src.index('/* Optional redesigned launcher'):src.index('int main (int argc, char *argv[])')]
c += r'''
int main(void) {
    assert(SDL_Init(0) == 0 && TTF_Init() == 0);
    screen = SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_ARGB8888); assert(screen);
    font.large = TTF_OpenFont("skeleton/SYSTEM/res/AtkinsonHyperlegible-Regular.ttf",24); assert(font.large);
    fontMutex = SDL_CreateMutex(); assert(fontMutex);
    Directory dir={0}; dir.path="/card"; dir.name="Home"; dir.entries=Array_new(); dir.alphas=IntArray_new();
    stack=Array_new(); stack->items[stack->count++]=&dir; top=&dir;
    Redesign_refreshTabs(); Redesign_setRoot(MENU_TAB_HOME);
    for (int resolution=0; resolution<2; resolution++) {
      if (resolution) {
        SDL_FreeSurface(screen);
        screen = SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
        assert(screen);
      }
      for (int l=1;l<=4;l++) {
        SDL_FillRect(screen,NULL,0); Redesign_draw(l);
        unsigned *pix=screen->pixels; int opaque=0, bright=0;
        for (int y=0;y<screen->h;y++) for (int x=0;x<screen->w;x++) {
            unsigned p=pix[y*screen->pitch/4+x];
            if (p>>24) opaque++;
            if ((p&0x00ffffff)>0xa0a0a0) bright++;
        }
        assert(opaque>10000 && bright>10);
        printf("%dx%d layout %d: %d opaque, %d bright pixels\n",screen->w,screen->h,l,opaque,bright);
      }
    }
    Redesign_switchTab(1);
    EntryArray_free(top->entries); IntArray_free(top->alphas); free(stack->items); free(stack);
    SDL_DestroyMutex(fontMutex); TTF_CloseFont(font.large); SDL_FreeSurface(screen); TTF_Quit(); SDL_Quit();
}
'''
pathlib.Path(sys.argv[2]).write_text(c)
PY
# SDL_CFLAGS and SDL_LIBS contain compiler arguments, not single paths.
# shellcheck disable=SC2086
${CC:-cc} -std=gnu99 -Wall -Wextra -I"$root/workspace/all/nextui" $SDL_CFLAGS "$tmp/test.c" $SDL_LIBS -o "$tmp/test"
(cd "$root" && SDL_VIDEODRIVER=dummy "$tmp/test")
