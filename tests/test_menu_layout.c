#include <assert.h>
#include <stdio.h>
#include "../workspace/all/nextui/menu_layout.h"

int main(void) {
    assert(MenuLayout_move(MENU_LAYOUT_LIST, 0, 0, 3, MENU_DOWN) == 0);
    assert(MenuLayout_move(MENU_LAYOUT_LIST, 0, 5, 3, MENU_UP) == 0);
    assert(MenuLayout_move(MENU_LAYOUT_LIST, 0, 5, 3, MENU_DOWN) == 1);
    assert(MenuLayout_move(MENU_LAYOUT_BACKDROP, 3, 5, 3, MENU_DOWN) == 4);
    assert(MenuLayout_move(MENU_LAYOUT_CAROUSEL, 0, 5, 3, MENU_LEFT) == 0);
    assert(MenuLayout_move(MENU_LAYOUT_CAROUSEL, 1, 5, 3, MENU_RIGHT) == 2);
    assert(MenuLayout_move(MENU_LAYOUT_GRID, 2, 8, 3, MENU_RIGHT) == 2);
    assert(MenuLayout_move(MENU_LAYOUT_GRID, 2, 8, 3, MENU_DOWN) == 5);
    assert(MenuLayout_move(MENU_LAYOUT_GRID, 5, 8, 3, MENU_DOWN) == 7);
    assert(MenuLayout_move(MENU_LAYOUT_GRID, 6, 8, 3, MENU_LEFT) == 6);
    assert(MenuLayout_gridStart(7, 8, 3, 2) == 6);
    assert(MenuLayout_gridStart(999, 8, 3, 2) == 6);
    assert(MenuLayout_gridStart(1, 8, 0, 0) == 1);
    for (int n = 1; n < 100; n++) for (int col = 1; col < 10; col++)
        for (int i = 0; i < n; i++) for (int dir = MENU_UP; dir <= MENU_RIGHT; dir++) {
            int j = MenuLayout_move(MENU_LAYOUT_GRID, i, n, col, dir);
            assert(j >= 0 && j < n);
        }
    puts("Menu layout navigation: OK");
}
