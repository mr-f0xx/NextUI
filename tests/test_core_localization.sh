#!/bin/sh
# Exercise the production overlay functions without SDL or a libretro SDK.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root/workspace/all/minarch/ma_options.c" "$tmp/test.c" <<'PY'
import sys
source = open(sys.argv[1], encoding='utf-8').read()
start = source.index('static void localized_string(')
end = source.index('\nvoid OptionList_vars(', start)
with open(sys.argv[2], 'w', encoding='utf-8') as out:
    out.write(r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef TEST_REAL_LIBRETRO
#include "libretro.h"
#else
#define RETRO_NUM_CORE_OPTION_VALUES_MAX 8
#endif
#define DEVICE_WIDTH 640
#define SCALE1(n) (n)
#define PADDING 4
typedef struct { char *key, *name, *desc, *full; int count, value, default_value; char **values, **labels; } Option;
typedef struct { char *key, *desc, *info; } OptionCategory;
typedef struct { int count; Option *options; OptionCategory *categories; } OptionList;
struct { OptionList core; } config;
struct { void *tiny, *medium; } font;
#ifndef TEST_REAL_LIBRETRO
struct retro_core_option_value { const char *value, *label; };
struct retro_core_option_definition { const char *key, *desc, *info; struct retro_core_option_value values[RETRO_NUM_CORE_OPTION_VALUES_MAX]; const char *default_value; };
struct retro_core_option_v2_category { const char *key, *desc, *info; };
struct retro_core_option_v2_definition { const char *key, *desc, *desc_categorized, *info, *info_categorized, *category_key; struct retro_core_option_value values[RETRO_NUM_CORE_OPTION_VALUES_MAX]; const char *default_value; };
struct retro_core_options_v2 { struct retro_core_option_v2_category *categories; struct retro_core_option_v2_definition *definitions; };
#endif
Option *OptionList_getOption(OptionList *list, const char *key) {
    for (int i = 0; i < list->count; i++) if (!strcmp(list->options[i].key, key)) return &list->options[i];
    return NULL;
}
int GFX_wrapText(void *f, char *s, int w, int lines) { (void)f; (void)s; (void)w; (void)lines; return 0; }
''')
    out.write(source[start:end])
    out.write(r'''
int main(void) {
    char *values[] = {strdup("off"), strdup("on"), NULL};
    char *labels[] = {values[0], strdup("Enabled"), NULL};
    Option option = {.key = "test", .name = strdup("English"), .desc = strdup("English info"), .full = strdup("English info"), .count = 2, .value = 1, .default_value = 0, .values = values, .labels = labels};
    OptionCategory cats[] = {{"video", strdup("Video"), strdup("Video info")}, {0}};
    config.core = (OptionList){1, &option, cats};
    struct retro_core_option_definition v1[] = {
        {.key="unknown", .desc="Ignored"},
        {.key="test", .desc="Français", .info="Description française", .values={{"on","Activé"},{"off","Désactivé"},{"other","Ignoré"}}},
        {0}
    };
    OptionList_applyLocal(NULL);
    OptionList_applyLocal(v1);
    assert(!strcmp(option.name,"Français") && !strcmp(option.desc,"Description française"));
    assert(!strcmp(option.labels[0],"Désactivé") && !strcmp(option.labels[1],"Activé"));
    assert(!strcmp(option.values[0],"off") && !strcmp(option.values[1],"on"));
    assert(option.value == 1 && option.default_value == 0);
    struct retro_core_option_v2_category lc[] = {{"video", "Vidéo", NULL}, {0}};
    struct retro_core_option_v2_definition ld[] = {{.key="test", .desc="Nom", .desc_categorized="Nom catégorisé", .values={{"on", NULL}}}, {0}};
    struct retro_core_options_v2 v2 = {lc, ld};
    OptionList_v2_applyLocal(&v2);
    assert(!strcmp(option.name,"Nom catégorisé"));
    assert(!strcmp(option.desc,"Description française"));
    assert(!strcmp(option.labels[1],"Activé"));
    assert(!strcmp(cats[0].desc,"Vidéo") && !strcmp(cats[0].info,"Video info"));
    OptionList_v2_applyLocal(NULL);
    for (int i = 0; i < 2; i++) { free(labels[i]); free(values[i]); }
    free(option.name); free(option.desc); free(option.full); free(cats[0].desc); free(cats[0].info);
    puts("Core localization and English fallback: OK");
}
''')
PY
${CC:-cc} -std=gnu99 -Wall -Wextra ${TEST_LIBRETRO_CFLAGS:-} "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
