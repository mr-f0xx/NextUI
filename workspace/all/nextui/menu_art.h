#ifndef NEXTUI_MENU_ART_H
#define NEXTUI_MENU_ART_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* The launcher's established per-game artwork convention. The result is only
 * published after the complete path fits and exists. No file is modified. */
static inline int MenuArt_gamePath(const char *game, char *out, size_t size,
                                   int (*file_exists)(const char *)) {
    if (!out || !size) return 0;
    out[0] = '\0';
    if (!game || !file_exists) return 0;
    const char *slash = strrchr(game, '/');
    if (!slash || !slash[1]) return 0;
    const char *name = slash + 1;
    const char *dot = strrchr(name, '.');
    size_t len = dot ? (size_t)(dot - name) : strlen(name);
    if (!len) return 0;
    size_t dir_len = (size_t)(slash - game);
    if (!dir_len) dir_len = 1; /* root directory */
    if (dir_len > 0x7fffffff || len > 0x7fffffff) return 0;
    int n = snprintf(out, size, "%.*s%s.media/%.*s.png", (int)dir_len, game,
                     dir_len == 1 && game[0] == '/' ? "" : "/", (int)len, name);
    if (n < 0 || (size_t)n >= size || !file_exists(out)) {
        out[0] = '\0';
        return 0;
    }
    return 1;
}
#endif
