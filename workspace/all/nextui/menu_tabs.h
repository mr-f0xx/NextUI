#ifndef NEXTUI_MENU_TABS_H
#define NEXTUI_MENU_TABS_H

#include <stddef.h>
#include <string.h>

/* Tab identities are stable even when some tabs are hidden. */
enum MenuTab {
    MENU_TAB_HOME,
    MENU_TAB_CONSOLES,
    MENU_TAB_COLLECTIONS,
    MENU_TAB_TOOLS,
    MENU_TAB_COUNT
};

typedef struct MenuTabVisibility {
    int consoles, collections, tools;
} MenuTabVisibility;

typedef struct MenuTabSelection {
    int selected, start, end;
} MenuTabSelection;

/* Home is always available, including on an empty card. */
static inline int MenuTabs_visible(MenuTabVisibility flags, enum MenuTab out[MENU_TAB_COUNT]) {
    int count = 0;
    out[count++] = MENU_TAB_HOME;
    if (flags.consoles) out[count++] = MENU_TAB_CONSOLES;
    if (flags.collections) out[count++] = MENU_TAB_COLLECTIONS;
    if (flags.tools) out[count++] = MENU_TAB_TOOLS;
    return count;
}

static inline int MenuTabs_index(const enum MenuTab *tabs, int count, enum MenuTab id) {
    if (!tabs) return -1;
    for (int i = 0; i < count; ++i) if (tabs[i] == id) return i;
    return -1;
}

/* Move among visible tabs. Negative and large deltas are safe. */
static inline int MenuTabs_step(int index, int count, int delta) {
    if (count <= 0) return 0;
    int a = index % count, b = delta % count;
    if (a < 0) a += count;
    if (b < 0) b += count;
    return a >= count - b ? a - (count - b) : a + b;
}

/* A removed tab falls back to Home rather than indexing a stale tab list. */
static inline enum MenuTab MenuTabs_resolve(const enum MenuTab *tabs, int count, enum MenuTab id) {
    if (MenuTabs_index(tabs, count, id) >= 0) return id;
    return count > 0 && tabs ? tabs[0] : MENU_TAB_HOME;
}

/* Match directory boundaries, not merely prefixes (/Roms is not /Roms2). */
static inline int MenuTabs_pathWithin(const char *path, const char *root) {
    if (!path || !root || !*root) return 0;
    size_t n = strlen(root);
    while (n > 1 && root[n - 1] == '/') --n;
    if (strncmp(path, root, n)) return 0;
    return (n == 1 && root[0] == '/') || path[n] == '\0' || path[n] == '/';
}

/* A remembered per-tab window must be revalidated when content changes. */
static inline MenuTabSelection MenuTabs_clamp(MenuTabSelection s, int count, int rows) {
    if (count <= 0) return (MenuTabSelection){0, 0, 0};
    if (rows < 1) rows = 1;
    if (s.selected < 0) s.selected = 0;
    if (s.selected >= count) s.selected = count - 1;
    int width = rows < count ? rows : count;
    if (s.start < 0) s.start = 0;
    if (s.start > count - width) s.start = count - width;
    if (s.selected < s.start) s.start = s.selected;
    if (s.selected >= s.start + width) s.start = s.selected - width + 1;
    s.end = s.start + width;
    return s;
}
#endif
