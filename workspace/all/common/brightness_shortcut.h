#ifndef NEXTUI_BRIGHTNESS_SHORTCUT_H
#define NEXTUI_BRIGHTNESS_SHORTCUT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* keymon runs independently of the UI, so read the persisted setting when a
 * volume button is used. Keep the last value if a settings rewrite is in
 * progress or the file cannot be read. Missing/old settings default to off. */
static int select_volume_brightness_enabled(void) {
    static int last_value = 0;
    const char *dir = getenv("SHARED_USERDATA_PATH");
    char path[1024], line[256];
    if (!dir || !dir[0] || snprintf(path, sizeof(path), "%s/minuisettings.txt", dir) >= (int)sizeof(path)) return last_value;
    FILE *file = fopen(path, "r");
    if (!file) return last_value;
    while (fgets(line, sizeof(line), file)) {
        int value;
        if (sscanf(line, "selectVolumeBrightness=%d", &value) == 1) {
            last_value = value != 0;
            break;
        }
    }
    fclose(file);
    return last_value;
}
#endif
