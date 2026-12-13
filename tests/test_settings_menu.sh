#!/bin/sh
# Exercise the real MenuItem code without requiring SDL or a device SDK.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/sdl.h" <<'SRC'
typedef struct SDL_Rect { int x, y, w, h; } SDL_Rect;
typedef struct SDL_Surface { int dummy; } SDL_Surface;
typedef struct TTF_Font { int dummy; } TTF_Font;
typedef struct SDL_Color { unsigned char r, g, b, a; } SDL_Color;
int SDL_BlitSurface(SDL_Surface *, SDL_Rect *, SDL_Surface *, SDL_Rect *);
SRC
cat > "$tmp/defines.h" <<'SRC'
#define LOG_error(...) ((void)0)
#define LOG_warn(...) ((void)0)
SRC
cat > "$tmp/api.h" <<'SRC'
void GFX_blitAsset(int, SDL_Rect *, SDL_Surface *, SDL_Rect *);
void GFX_blitText(TTF_Font *, const char *, int, SDL_Color, SDL_Surface *, SDL_Rect *);
void GFX_blitPillDark(int, SDL_Surface *, SDL_Rect *);
void GFX_blitPillLight(int, SDL_Surface *, SDL_Rect *);
void GFX_blitMessage(TTF_Font *, char *, SDL_Surface *, SDL_Rect *);
SRC
cat > "$tmp/test.cpp" <<'SRC'
#include "menu.hpp"
#include <cassert>
#include <iostream>
SRC
sed -n '/^MenuItem::MenuItem(ListItemType type, const std::string &name, const std::string &desc,$/,/^InputReactionHint MenuItem::handleInput/{ /^InputReactionHint MenuItem::handleInput/!p; }' "$root/workspace/all/settings/menu.cpp" >> "$tmp/test.cpp"
cat >> "$tmp/test.cpp" <<'SRC'
InputReactionHint MenuItem::handleInput(int &) { return Unhandled; }
bool MenuItem::next(int) { return false; }
bool MenuItem::prev(int) { return false; }
int main() {
    // In-Game contains two submenu-only entries with no values or labels.
    MenuItem submenu(ListItemType::Generic, "Notifications", "", {}, {}, nullptr, nullptr, nullptr, DeferToSubmenu, nullptr);
    assert(!submenu.getValue().has_value());
    assert(submenu.getLabel().empty());
    bool enabled = true;
    MenuItem toggle(ListItemType::Generic, "Quick resume", "", {false, true}, {"Off", "On"}, [&]() -> std::any { return enabled; });
    assert(std::any_cast<bool>(toggle.getValue()));
    assert(toggle.getLabel() == "On");
    enabled = false; toggle.reselect();
    assert(!std::any_cast<bool>(toggle.getValue()));
    assert(toggle.getLabel() == "Off");
    std::cout << "Settings submenu entries and toggles: OK\n";
}
SRC
${CXX:-c++} -std=c++17 -pthread -I"$tmp" -I"$root/workspace/all/settings" "$tmp/test.cpp" -o "$tmp/test"
"$tmp/test"
