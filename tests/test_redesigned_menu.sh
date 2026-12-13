#!/bin/sh
# Compile and exercise the actual launcher tab-building and drawing functions
# against small SDL/device stubs. Hardware rendering still needs device testing.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/test.c" <<'SRC'
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu_tabs.h"
#include "menu_layout.h"
#define MAX_PATH 512
#define MAIN_ROW_COUNT 6
#define SDCARD_PATH "/card"
#define PLATFORM "test"
#define SCALE1(x) (x)
#define PILL_SIZE 24
#define SDL_BLENDMODE_BLEND 1
#define TR(a,b) (a)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
typedef struct { unsigned char r,g,b,a; } SDL_Color;
typedef struct { int x,y,w,h; } SDL_Rect;
typedef struct { int w,h; void *format; } SDL_Surface;
typedef struct { int count; void **items; } Array;
typedef struct { int count; int items[27]; } IntArray;
typedef struct { char *path, *name; int alpha; } Entry;
typedef struct { char *path, *name; Array *entries; IntArray *alphas; int selected,start,end; } Directory;
static Array *stack;
static Directory *top;
static int simple_mode;
static SDL_Surface surface = {640, 480, 0}, *screen = &surface;
static struct { void *large; } font;
static void *fontMutex;
static Array *Array_new(void) { Array *a=calloc(1,sizeof(*a)); a->items=calloc(4,sizeof(void*)); return a; }
static Array *items(int n) { Array *a=Array_new(); for(int i=0;i<n;i++) { Entry *e=calloc(1,sizeof(*e)); e->name=strdup("Game"); e->path=strdup("/Roms/game.gba"); a->items[a->count++]=e; } return a; }
static void EntryArray_free(Array *a) { for(int i=0;i<a->count;i++){Entry *e=a->items[i];free(e->name);free(e->path);free(e);}free(a->items);free(a); }
static void DirectoryArray_pop(Array *a) { Directory *d=a->items[--a->count]; EntryArray_free(d->entries); free(d->alphas); free(d); }
static IntArray *IntArray_new(void) { return calloc(1,sizeof(IntArray)); }
static void IntArray_free(IntArray *a) { free(a); }
static void IntArray_push(IntArray *a, int v) { assert(a->count<27); a->items[a->count++]=v; }
static int CFG_getShowCollections(void){return 1;} static int CFG_getShowTools(void){return 1;}
static int CFG_getShowRecents(void){return 1;} static int hasCollections(void){return 1;} static int hasTools(void){return 1;}
static Array *getRoms(void){return items(2);} static Array *getRecents(void){return items(3);}
static Array *getCollections(void){return items(1);} static Array *getEntries(char *p){(void)p;return items(1);}
static int menuArtExists(const char *p){(void)p;return 0;}
static int MenuArt_gamePath(const char*a,char*b,size_t c,int(*d)(const char*)){(void)a;(void)b;(void)c;(void)d;return 0;}
static int SDL_MapRGB(void *f,int r,int g,int b){(void)f;(void)r;(void)g;(void)b;return 0;}
static void SDL_FillRect(SDL_Surface*a,SDL_Rect*b,int c){(void)a;(void)b;(void)c;}
static void SDL_LockMutex(void *p){(void)p;} static void SDL_UnlockMutex(void *p){(void)p;}
static SDL_Surface *TTF_RenderUTF8_Blended(void*f,const char*s,SDL_Color c){(void)f;(void)s;(void)c;return NULL;}
static void SDL_BlitSurface(SDL_Surface*a,SDL_Rect*b,SDL_Surface*c,SDL_Rect*d){(void)a;(void)b;(void)c;(void)d;}
static void SDL_BlitScaled(SDL_Surface*a,void*b,SDL_Surface*c,SDL_Rect*d){(void)a;(void)b;(void)c;(void)d;}
static void SDL_SetSurfaceBlendMode(SDL_Surface*s,int v){(void)s;(void)v;} static void SDL_SetSurfaceAlphaMod(SDL_Surface*s,int v){(void)s;(void)v;}
static void SDL_FreeSurface(SDL_Surface*s){(void)s;} static SDL_Surface *IMG_Load(const char*p){(void)p;return NULL;}
static void GFX_blitButtonGroup(char **a,int b,SDL_Surface*c,int d){(void)a;(void)b;(void)c;(void)d;}
SRC
sed -n '/^\/\* Optional redesigned launcher/,/^int main (int argc, char \*argv\[\])/ { /^int main (int argc, char \*argv\[\])/!p; }' "$root/workspace/all/nextui/nextui.c" >> "$tmp/test.c"
cat >> "$tmp/test.c" <<'SRC'
int main(void) {
    Directory dir={0}; dir.path="/card"; dir.name="Home"; dir.entries=Array_new(); dir.alphas=IntArray_new();
    stack=Array_new(); stack->items[stack->count++]=&dir; top=&dir;
    Redesign_refreshTabs(); assert(redesign_tab_count==4);
    Directory *tools=calloc(1,sizeof(*tools)); tools->path="/card/Tools"; tools->name="Tools";
    tools->entries=items(1); tools->alphas=IntArray_new(); stack->items[stack->count++]=tools; top=tools;
    Redesign_openHome(); assert(stack->count==1 && top==&dir && redesign_tab==MENU_TAB_HOME);
    Redesign_setRoot(MENU_TAB_HOME); assert(top->entries->count==3);
    top->selected=2; Redesign_switchTab(1); assert(redesign_tab==MENU_TAB_CONSOLES && top->entries->count==2);
    for(int layout=1;layout<=4;layout++) Redesign_draw(layout);
    top->selected=999; Redesign_draw(4); assert(top->selected==1);
    char long_name[4096]; memset(long_name, 'x', sizeof(long_name) - 1); long_name[sizeof(long_name)-1] = 0;
    Redesign_text(screen, long_name, (SDL_Rect){0,0,100,30}, 0);
    Redesign_switchTab(-1); assert(top->selected==2 && top->entries->count==3);
    EntryArray_free(top->entries); top->entries=Array_new(); top->selected=0;
    for(int layout=1;layout<=4;layout++) Redesign_draw(layout);
    EntryArray_free(top->entries); IntArray_free(top->alphas); free(stack->items); free(stack);
    puts("Redesigned menu root, tabs, and layout rendering: OK");
}
SRC
${CC:-cc} -std=gnu99 -Wall -Wextra -Werror -I"$root/workspace/all/nextui" "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
