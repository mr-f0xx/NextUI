#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "../workspace/all/nextui/menu_tabs.h"

int main(void) {
    enum MenuTab tabs[MENU_TAB_COUNT];
    int n = MenuTabs_visible((MenuTabVisibility){0, 0, 0}, tabs);
    assert(n == 1 && tabs[0] == MENU_TAB_HOME);
    n = MenuTabs_visible((MenuTabVisibility){1, 0, 1}, tabs);
    assert(n == 3 && tabs[1] == MENU_TAB_CONSOLES && tabs[2] == MENU_TAB_TOOLS);
    assert(MenuTabs_index(tabs, n, MENU_TAB_COLLECTIONS) == -1);
    assert(MenuTabs_resolve(tabs, n, MENU_TAB_COLLECTIONS) == MENU_TAB_HOME);
    assert(MenuTabs_step(0, n, -1) == 2 && MenuTabs_step(2, n, 1) == 0);
    assert(MenuTabs_step(INT_MAX, n, INT_MAX) >= 0);
    assert(MenuTabs_step(INT_MIN, n, INT_MIN) >= 0);
    assert(MenuTabs_pathWithin("/card/Roms/GBA/game.gba", "/card/Roms/"));
    assert(!MenuTabs_pathWithin("/card/Roms-old/game.gba", "/card/Roms"));
    assert(!MenuTabs_pathWithin(NULL, "/card/Roms"));
    MenuTabSelection s = MenuTabs_clamp((MenuTabSelection){99, 99, 105}, 7, 3);
    assert(s.selected == 6 && s.start == 4 && s.end == 7);
    s = MenuTabs_clamp(s, 0, 3);
    assert(!s.selected && !s.start && !s.end);
    for (int count = 1; count < 80; ++count)
        for (int rows = 1; rows < 12; ++rows)
            for (int selected = -2; selected <= count + 2; ++selected) {
                s = MenuTabs_clamp((MenuTabSelection){selected, 2, 6}, count, rows);
                assert(s.start >= 0 && s.start <= s.selected && s.selected < s.end && s.end <= count);
            }
    puts("Menu tab visibility and selection: OK");
}
