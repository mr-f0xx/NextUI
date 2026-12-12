#!/bin/sh
# Exercise the actual ambient-zone selection and cache logic with mock hardware.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/test.c" <<'SRC'
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define MAX_LIGHTS 5
#define LOG_error(...) ((void)0)
typedef struct { char filename[255]; int effect, speed, brightness, inbrightness, cycles; uint32_t color1, color2; } LightSettings;
static LightSettings lightsDefault[MAX_LIGHTS], lightsAmbient[MAX_LIGHTS], (*lights)[MAX_LIGHTS] = &lightsAmbient;
static int lights_initialized = 1, count = 5, writes[MAX_LIGHTS];
static int LEDS_getCount(void) { return count; }
static uint32_t GFX_extract_average_color(const void *data, unsigned w, unsigned h, size_t pitch) { (void)data; (void)w; (void)h; (void)pitch; return 0x123456; }
static void write_one(LightSettings *l) { writes[l - *lights]++; }
static void PLAT_setLedBrightness(LightSettings *l) { write_one(l); }
static void PLAT_setLedInbrightness(LightSettings *l) { write_one(l); }
static void PLAT_setLedEffectCycles(LightSettings *l) { write_one(l); }
static void PLAT_setLedEffectSpeed(LightSettings *l) { write_one(l); }
static void PLAT_setLedColor(LightSettings *l) { write_one(l); }
static void PLAT_setLedEffect(LightSettings *l) { write_one(l); }
SRC
sed -n '/^void GFX_setAmbientColor(/,/^void GFX_flip(/{ /^void GFX_flip(/!p; }' "$root/workspace/all/common/api.c" >> "$tmp/test.c"
sed -n '/^typedef struct {$/,/^void LEDS_initLeds()/p' "$root/workspace/all/common/api.c" | sed -n '/^typedef struct {$/,$p' > /dev/null
# Extract starting at the unique cache typedef comment.
sed -n '/^\/\* Only enabled for the Brick Pro/,/^void LEDS_initLeds()/{ /^void LEDS_initLeds()/!p; }' "$root/workspace/all/common/api.c" >> "$tmp/test.c"
cat >> "$tmp/test.c" <<'SRC'
int main(void) {
    const char *names[] = {"f1", "f2", "m", "lr", "rear"};
    for (int i = 0; i < 5; ++i) { strcpy(lightsDefault[i].filename, names[i]); lightsDefault[i].color1 = i + 1; lightsDefault[i].brightness = 30; lightsDefault[i].inbrightness = 40; }
    GFX_setAmbientColor(NULL, 0, 0, 0, 4);
    assert(lightsAmbient[4].color1 == 0x123456 && lightsAmbient[3].color1 == 4);
    GFX_setAmbientColor(NULL, 0, 0, 0, 6);
    assert(lightsAmbient[3].color1 == 0x123456 && lightsAmbient[4].color1 == 5);
    GFX_setAmbientColor(NULL, 0, 0, 0, 7);
    assert(lightsAmbient[3].color1 == 0x123456 && lightsAmbient[4].color1 == 0x123456);
    GFX_setAmbientColor(NULL, 0, 0, 0, 1);
    for (int i = 0; i < 5; ++i) assert(lightsAmbient[i].color1 == 0x123456);
    LEDS_updateLeds(false);
    for (int i = 0; i < 5; ++i) assert(writes[i] == 5);
    LEDS_updateLeds(false);
    for (int i = 0; i < 5; ++i) assert(writes[i] == 5);
    lightsAmbient[3].color1++;
    LEDS_updateLeds(false);
    assert(writes[3] == 10 && writes[2] == 5 && writes[4] == 5);
    LEDS_updateLeds(true);
    for (int i = 0; i < 5; ++i) assert(writes[i] == (i == 3 ? 15 : 10));
    puts("Brick Pro ambient zones and state cache: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra -Werror "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
cat > "$tmp/vib.c" <<'SRC'
#include <assert.h>
#include <stdio.h>
#define MIN_STRENGTH 0
#define MAX_STRENGTH 65535
#define NUM_INCREMENTS 10
static int pulses, peak;
static void VIB_setStrength(int value) { if (value) { ++pulses; peak = value; } }
static int fake_sleep(unsigned n) { (void)n; return 0; }
#define usleep fake_sleep
SRC
sed -n '/^int VIB_scaleStrength(int strength)/,/^\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\//{ /^\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\/\//!p; }' "$root/workspace/all/common/api.c" >> "$tmp/vib.c"
cat >> "$tmp/vib.c" <<'SRC'
int main(void) {
    VIB_triplePulse(5, 1, 1); assert(pulses == 3 && peak == VIB_scaleStrength(5));
    pulses = peak = 0; VIB_doublePulse(5, 1, 1); assert(pulses == 2 && peak == VIB_scaleStrength(5));
    puts("Rumble pulse scaling: OK");
}
SRC
${CC:-cc} -std=c99 -Wall -Wextra -Werror "$tmp/vib.c" -o "$tmp/vib"
"$tmp/vib"
