#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../workspace/all/nextui/menu_art.h"
static const char *expected;
static int exists_file(const char *path) { return expected && strcmp(path, expected) == 0; }
int main(void) {
    char path[128];
    expected = "/Roms/GBA/.media/Test.Game.png";
    assert(MenuArt_gamePath("/Roms/GBA/Test.Game.gba", path, sizeof(path), exists_file));
    assert(!strcmp(path, expected));
    expected = "/.media/Test.png";
    assert(MenuArt_gamePath("/Test.gba", path, sizeof(path), exists_file));
    assert(!strcmp(path, expected));
    assert(!MenuArt_gamePath("/Roms/GBA/Test.gba", path, 8, exists_file) && !path[0]);
    assert(!MenuArt_gamePath("/Roms/GBA/Test.gba", path, sizeof(path), exists_file) && !path[0]);
    assert(!MenuArt_gamePath("Test.gba", path, sizeof(path), exists_file));
    assert(!MenuArt_gamePath(NULL, path, sizeof(path), exists_file));
    puts("Menu artwork path resolution: OK");
}
