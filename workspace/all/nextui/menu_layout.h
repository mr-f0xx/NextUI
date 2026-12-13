#ifndef NEXTUI_MENU_LAYOUT_H
#define NEXTUI_MENU_LAYOUT_H

/* Device-independent navigation shared by the optional menu layouts.
 * Indices are always indices into the launcher's existing directory, never
 * copies of entries. This keeps launch, resume and directory ownership intact. */
enum MenuLayout {
    MENU_LAYOUT_LIST,
    MENU_LAYOUT_GRID,
    MENU_LAYOUT_CAROUSEL,
    MENU_LAYOUT_BACKDROP,
    MENU_LAYOUT_COUNT
};
enum MenuDirection { MENU_UP, MENU_DOWN, MENU_LEFT, MENU_RIGHT };

/* Move without wrapping: a held direction cannot unexpectedly jump to a
 * different end of a large library. Partial last rows stay reachable. */
static inline int MenuLayout_move(enum MenuLayout layout, int selected,
                                  int count, int columns,
                                  enum MenuDirection direction) {
    if (count <= 0) return 0;
    if (selected < 0) selected = 0;
    if (selected >= count) selected = count - 1;
    if (columns < 1) columns = 1;
    int next = selected;
    if (layout == MENU_LAYOUT_GRID) {
        switch (direction) {
        case MENU_LEFT: if (selected % columns) --next; break;
        case MENU_RIGHT: if (selected % columns != columns - 1 && selected + 1 < count) ++next; break;
        case MENU_UP: if (selected >= columns) next -= columns; break;
        case MENU_DOWN:
            if (selected + columns < count) next += columns;
            else if (selected / columns < (count - 1) / columns) next = count - 1;
            break;
        }
    } else if (layout == MENU_LAYOUT_CAROUSEL) {
        if (direction == MENU_LEFT && selected > 0) --next;
        if (direction == MENU_RIGHT && selected + 1 < count) ++next;
    } else {
        if (direction == MENU_UP && selected > 0) --next;
        if (direction == MENU_DOWN && selected + 1 < count) ++next;
    }
    return next;
}

/* First item in the visible grid page. Works for tiny screens, short lists,
 * and partially populated last pages without returning an invalid index. */
static inline int MenuLayout_gridStart(int selected, int count, int columns, int rows) {
    if (count <= 0) return 0;
    if (columns < 1) columns = 1;
    if (rows < 1) rows = 1;
    if (selected < 0) selected = 0;
    if (selected >= count) selected = count - 1;
    int selected_row = selected / columns;
    int first_row = (selected_row / rows) * rows;
    return first_row * columns;
}
#endif
