extern "C"
{
#include "msettings.h"

#include "defines.h"
#include "api.h"
#include "i18n.h"
#include "utils.h"
#include "displaycal.h"
#include "ra_auth.h"
#include "ra_sync.h"
}

#include <csignal>
#include <cstdlib>
#include <cctype>
#include <dirent.h>
#include <sys/stat.h>
#include <fstream>
#include <memory>
#include <sstream>
#include <regex>
#include <thread>
#include <atomic>
#include <mutex>
#include <algorithm>
#include "wifimenu.hpp"
#include "btmenu.hpp"
#include "keyboardprompt.hpp"
#include "colorpickermenu.hpp"
#include "palettemenu.hpp"
#include "fnbuttonmenu.hpp"

#define BUSYBOX_STOCK_VERSION "1.27.2"

static int appQuit = false;
static bool appSuspend = false;

static void sigHandler(int sig)
{
    switch (sig)
    {
    case SIGINT:
    case SIGTERM:
        appQuit = true;
        break;
    case SIGSTOP:
        appSuspend = true;
        break;
    case SIGCONT:
        appSuspend = false;
        break;
    default:
        break;
    }
}

struct Context
{
    MenuList *menu;
    SDL_Surface *screen;
    int dirty;
    int show_setting;

    // Either the app manages these, or we account for the space and let the menu draw it
    // We could hardcode the behavior down below, but this should also serve as demo code
    // for how to use menu.cpp in different ways depending on the needs of the app
    bool appManagesTitle = false;
    bool appManagesIndicator = true;
    bool appManagesHints = false;
};

// This is all the MinUiSettings stuff, for now just copied over from the old settings app

static const std::vector<std::any> colors = {
    0x000022U, 0x000044U, 0x000066U, 0x000088U, 0x0000AAU, 0x0000CCU, 0x1e2329U, 0x3366FFU, 0x4D7AFFU, 0x6699FFU, 0x80B3FFU, 0x99CCFFU, 0xB3D9FFU,
    0x002222U, 0x004444U, 0x006666U, 0x008888U, 0x00AAAAU, 0x00CCCCU, 0x33FFFFU, 0x4DFFFFU, 0x66FFFFU, 0x80FFFFU, 0x99FFFFU, 0xB3FFFFU,
    0x002200U, 0x004400U, 0x006600U, 0x008800U, 0x00AA00U, 0x00CC00U, 0x33FF33U, 0x4DFF4DU, 0x66FF66U, 0x80FF80U, 0x99FF99U, 0xB3FFB3U,
    0x220022U, 0x440044U, 0x660066U, 0x880088U, 0x9B2257U, 0xAA00AAU, 0xCC00CCU, 0xFF33FFU, 0xFF4DFFU, 0xFF66FFU, 0xFF80FFU, 0xFF99FFU, 0xFFB3FFU,
    0x110022U, 0x220044U, 0x330066U, 0x440088U, 0x5500AAU, 0x6600CCU, 0x8833FFU, 0x994DFFU, 0xAA66FFU, 0xBB80FFU, 0xCC99FFU, 0xDDB3FFU,
    0x220000U, 0x440000U, 0x660000U, 0x880000U, 0xAA0000U, 0xCC0000U, 0xFF3333U, 0xFF4D4DU, 0xFF6666U, 0xFF8080U, 0xFF9999U, 0xFFB3B3U,
    0x222200U, 0x444400U, 0x666600U, 0x888800U, 0xAAAA00U, 0xCCCC00U, 0xFFFF33U, 0xFFFF4DU, 0xFFFF66U, 0xFFFF80U, 0xFFFF99U, 0xFFFFB3U,
    0x221100U, 0x442200U, 0x663300U, 0x884400U, 0xAA5500U, 0xCC6600U, 0xFF8833U, 0xFF994DU, 0xFFAA66U, 0xFFBB80U, 0xFFCC99U, 0xFFDDB3U,
    0x000000U, 0x141414U, 0x282828U, 0x3C3C3CU, 0x505050U, 0x646464U, 0x8C8C8CU, 0xA0A0A0U, 0xB4B4B4U, 0xC8C8C8U, 0xDCDCDCU, 0xFFFFFFU};
// all colors above but as strings
static const std::vector<std::string> color_strings = {
    "0x000022", "0x000044", "0x000066", "0x000088", "0x0000AA", "0x0000CC", "0x1E2329", "0x3366FF", "0x4D7AFF", "0x6699FF", "0x80B3FF", "0x99CCFF", "0xB3D9FF",
    "0x002222", "0x004444", "0x006666", "0x008888", "0x00AAAA", "0x00CCCC", "0x33FFFF", "0x4DFFFF", "0x66FFFF", "0x80FFFF", "0x99FFFF", "0xB3FFFF",
    "0x002200", "0x004400", "0x006600", "0x008800", "0x00AA00", "0x00CC00", "0x33FF33", "0x4DFF4D", "0x66FF66", "0x80FF80", "0x99FF99", "0xB3FFB3",
    "0x220022", "0x440044", "0x660066", "0x880088", "0x9B2257", "0xAA00AA", "0xCC00CC", "0xFF33FF", "0xFF4DFF", "0xFF66FF", "0xFF80FF", "0xFF99FF", "0xFFB3FF",
    "0x110022", "0x220044", "0x330066", "0x440088", "0x5500AA", "0x6600CC", "0x8833FF", "0x994DFF", "0xAA66FF", "0xBB80FF", "0xCC99FF", "0xDDB3FF",
    "0x220000", "0x440000", "0x660000", "0x880000", "0xAA0000", "0xCC0000", "0xFF3333", "0xFF4D4D", "0xFF6666", "0xFF8080", "0xFF9999", "0xFFB3B3",
    "0x222200", "0x444400", "0x666600", "0x888800", "0xAAAA00", "0xCCCC00", "0xFFFF33", "0xFFFF4D", "0xFFFF66", "0xFFFF80", "0xFFFF99", "0xFFFFB3",
    "0x221100", "0x442200", "0x663300", "0x884400", "0xAA5500", "0xCC6600", "0xFF8833", "0xFF994D", "0xFFAA66", "0xFFBB80", "0xFFCC99", "0xFFDDB3",
    "0x000000", "0x141414", "0x282828", "0x3C3C3C", "0x505050", "0x646464", "0x8C8C8C", "0xA0A0A0", "0xB4B4B4", "0xC8C8C8", "0xDCDCDC", "0xFFFFFF"};

struct FontEntry {
    std::string filename;
    std::string label;
};

static std::vector<FontEntry> enumerateFonts() {
    std::vector<FontEntry> fonts;
    fonts.push_back({"font1.ttf", "Next"});
    fonts.push_back({"font2.ttf", "OG"});

    DIR *dir = opendir(RES_PATH);
    if (dir) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (ent->d_name[0] == '.') continue;
            // skip built-in/system fonts (font1/font2 already added above)
            if (strcmp(ent->d_name, "font1.ttf") == 0 || strcmp(ent->d_name, "font2.ttf") == 0)
                continue;
            if (strncmp(ent->d_name, "BPreplay", 8) == 0)
                continue;
            size_t len = strlen(ent->d_name);
            if (len < 5) continue;
            const char *ext = ent->d_name + len - 4;
            if (strcasecmp(ext, ".ttf") != 0 && strcasecmp(ext, ".otf") != 0)
                continue;

            // build display name: strip extension, replace underscores
            std::string label(ent->d_name, len - 4);
            std::replace(label.begin(), label.end(), '_', ' ');
            if (label.size() > 8 && label.compare(label.size() - 8, 8, "-Regular") == 0) label.resize(label.size() - 8);
            const std::pair<const char *, const char *> names[] = {
                {"BungeeInline", "Bungee Inline"}, {"PixelifySans", "Pixelify Sans"},
                {"Micro5", "Micro 5"}, {"JetBrainsMono", "JetBrains Mono"},
                {"AtkinsonHyperlegible", "Atkinson Hyperlegible"}
            };
            for (const auto &name : names) if (label == name.first) { label = name.second; break; }

            fonts.push_back({std::string(ent->d_name), label});
        }
        closedir(dir);
    }

    std::sort(fonts.begin() + 2, fonts.end(), [](const FontEntry &a, const FontEntry &b) { return a.label < b.label; });
    return fonts;
}

static const std::vector<std::any>    screen_timeout_secs = {0U, 5U, 10U, 15U, 30U, 45U, 60U, 90U, 120U, 240U, 360U, 600U};
static std::vector<std::string> screen_timeout_labels = {"Never", "5s", "10s", "15s", "30s", "45s", "60s", "90s", "2m", "4m", "6m", "10m"};

static const std::vector<std::any>    sleep_timeout_secs = {5U, 10U, 15U, 30U, 45U, 60U, 90U, 120U, 240U, 360U, 600U};
static const std::vector<std::string> sleep_timeout_labels = {"5s", "10s", "15s", "30s", "45s", "60s", "90s", "2m", "4m", "6m", "10m"};

static std::vector<std::string> on_off = {"Off", "On"};

static std::vector<std::string> scaling_strings = {"Fullscreen", "Fit", "Fill"};
static const std::vector<std::any> scaling = {(int)GFX_SCALE_FULLSCREEN, (int)GFX_SCALE_FIT, (int)GFX_SCALE_FILL};

// Notification duration options (in seconds)
static const std::vector<std::any> notify_duration_values = {1, 2, 3, 4, 5};
static const std::vector<std::string> notify_duration_labels = {"1s", "2s", "3s", "4s", "5s"};

// Progress notification duration options (in seconds, 0 = disabled)
static const std::vector<std::any> progress_duration_values = {0, 1, 2, 3, 4, 5};
static std::vector<std::string> progress_duration_labels = {"Off", "1s", "2s", "3s", "4s", "5s"};

// Menu transition mode options
static const std::vector<std::any>    transition_mode_values = {(int)TRANSITION_OFF, (int)TRANSITION_SNAPPY, (int)TRANSITION_COMFY};
static std::vector<std::string> transition_mode_labels = {"Off", "Snappy", "Comfy"};

// Game switcher curtain opacity options (0-100)
static const std::vector<std::any>    curtain_opacity_values = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
static std::vector<std::string> curtain_opacity_labels = {"Off", "10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%"};

// Input prompt style options
static const std::vector<std::any>    input_prompt_style_values = {(int)INPUT_STYLE_TEXT, (int)INPUT_STYLE_ABXY, (int)INPUT_STYLE_CARDINALS, (int)INPUT_STYLE_SHAPES};
static std::vector<std::string> input_prompt_style_labels = {"Text", "ABXY", "Cardinals", "Shapes"};

// RetroAchievements sort order options
static const std::vector<std::any> ra_sort_values = {
    (int)RA_SORT_UNLOCKED_FIRST,
    (int)RA_SORT_DISPLAY_ORDER_FIRST,
    (int)RA_SORT_DISPLAY_ORDER_LAST,
    (int)RA_SORT_WON_BY_MOST,
    (int)RA_SORT_WON_BY_LEAST,
    (int)RA_SORT_POINTS_MOST,
    (int)RA_SORT_POINTS_LEAST,
    (int)RA_SORT_TITLE_AZ,
    (int)RA_SORT_TITLE_ZA,
    (int)RA_SORT_TYPE_ASC,
    (int)RA_SORT_TYPE_DESC
};
static std::vector<std::string> ra_sort_labels = {
    "Unlocked First",
    "Display Order (First)",
    "Display Order (Last)",
    "Won By (Most)",
    "Won By (Least)",
    "Points (Most)",
    "Points (Least)",
    "Title (A-Z)",
    "Title (Z-A)",
    "Type (Asc)",
    "Type (Desc)"
};

namespace {
    struct ColorDef { int id; const char *name; const char *desc; uint32_t defaultColor; };
    static const ColorDef g_colorDefs[] = {
        {1, "Main Color",             "The color used to render main UI elements.",                          CFG_DEFAULT_COLOR1},
        {2, "Primary Accent Color",   "The color used to highlight important things in the user interface.", CFG_DEFAULT_COLOR2},
        {3, "Secondary Accent Color", "A secondary highlight color.",                                        CFG_DEFAULT_COLOR3},
        {4, "List Text",              "List text color",                                                     CFG_DEFAULT_COLOR4},
        {5, "List Text Selected",     "List selected text color",                                            CFG_DEFAULT_COLOR5},
        {6, "Hint info Color",        "Color for button hints and info",                                     CFG_DEFAULT_COLOR6},
        {7, "Background Color",       "Background color used when no background image is set.",              CFG_DEFAULT_COLOR7},
    };

    static const char *colorName(const ColorDef &def) {
        static const char *names[] = {"Couleur principale", "Accent principal", "Accent secondaire",
            "Texte des listes", "Texte sélectionné", "Indications", "Arrière-plan"};
        return CFG_getLanguage() == 1 && def.id >= 1 && def.id <= 7 ? names[def.id - 1] : def.name;
    }
    static const char *colorDesc(const ColorDef &def) {
        static const char *descs[] = {"Couleur principale de l’interface.", "Couleur des éléments importants.",
            "Couleur secondaire des éléments importants.", "Couleur du texte des listes.",
            "Couleur du texte sélectionné.", "Couleur des indications et informations.",
            "Couleur de fond en l’absence d’image."};
        return CFG_getLanguage() == 1 && def.id >= 1 && def.id <= 7 ? descs[def.id - 1] : def.desc;
    }

    static std::vector<ColorPreset> buildColorPresets(int excludeId)
    {
        std::vector<ColorPreset> result;
        for (const auto &def : g_colorDefs)
        {
            if (def.id != excludeId)
                result.push_back({CFG_getColor(def.id), colorName(def)});
        }
        return result;
    }

    std::string execCommand(const char* cmd) {
        std::array<char, 128> buffer;
        std::string result;

        // Redirect stderr to stdout using 2>&1
        std::string fullCmd = std::string(cmd) + " 2>&1";
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(fullCmd.c_str(), "r"), pclose);
        if (!pipe) throw std::runtime_error("popen() failed!");

        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }

        return result;
    }

    std::string extractBusyBoxVersion(const std::string& output) {
        std::regex versionRegex(R"(BusyBox\s+(v[\d.]+))");
        std::smatch match;
        if (std::regex_search(output, match, versionRegex)) {
            return match.str(1);
        }
        return "";
    }

    class DeviceInfo {
    public:
        enum Vendor {
            Unknown,
            Trimui,
            Miyoo,
            Anbernic
        };

        enum Model {
            UnknownModel,
            Brick,
            BrickPro,
            SmartPro,
            SmartProS,
            Flip,
            RG40XXV,
            RG40XXH,
            RG34XX,
            RG34XXSP,
            RGSP, // RG34XXSP panel, no sticks
            RG35XXPlus, // Plus and 2024 both report RG35xx
            RG35XXH,
            RG35XXSP,
            RG35XXPRO,
            RG28XX,
            RGCubeXX
        };

        enum Platform {
            UnknownPlatform,
            tg5040,
            tg5050,
            my355,
            h700
        };

        DeviceInfo() {
            char* device = getenv("DEVICE");
            if (device) {
                if(exactMatch("brick", device)) {
                    m_vendor = Trimui;
                    m_model = Brick;
                    m_platform = tg5040;
                } else if(exactMatch("brickpro", device)) {
                    m_vendor = Trimui;
                    m_model = BrickPro;
                    m_platform = tg5040;
                } else if(exactMatch("smartpro", device)) {
                    m_vendor = Trimui;
                    m_model = SmartPro;
                    m_platform = tg5040;
                } else if(exactMatch("smartpros", device)) {
                    m_vendor = Trimui;
                    m_model = SmartProS;
                    m_platform = tg5050;
                } else if(exactMatch("my355", device)) {
                    m_vendor = Trimui;
                    m_model = Flip;
                    m_platform = my355;
                } else if(exactMatch("rg40xxv", device)) {
                    m_vendor = Anbernic;
                    m_model = RG40XXV;
                    m_platform = h700;
                } else if(exactMatch("rg40xxh", device)) {
                    m_vendor = Anbernic;
                    m_model = RG40XXH;
                    m_platform = h700;
                } else if(exactMatch("rg35xxplus", device)) {
                    m_vendor = Anbernic;
                    m_model = RG35XXPlus;
                    m_platform = h700;
                } else if(exactMatch("rg35xxh", device)) {
                    m_vendor = Anbernic;
                    m_model = RG35XXH;
                    m_platform = h700;
                } else if(exactMatch("rg35xxsp", device)) {
                    m_vendor = Anbernic;
                    m_model = RG35XXSP;
                    m_platform = h700;
                } else if(exactMatch("rg35xxpro", device)) {
                    m_vendor = Anbernic;
                    m_model = RG35XXPRO;
                    m_platform = h700;
                } else if(exactMatch("rg34xx", device)) {
                    m_vendor = Anbernic;
                    m_model = RG34XX;
                    m_platform = h700;
                } else if(exactMatch("rg34xxsp", device)) {
                    m_vendor = Anbernic;
                    m_model = RG34XXSP;
                    m_platform = h700;
                } else if(exactMatch("rgsp", device)) {
                    m_vendor = Anbernic;
                    m_model = RGSP;
                    m_platform = h700;
                } else if(exactMatch("rg28xx", device)) {
                    m_vendor = Anbernic;
                    m_model = RG28XX;
                    m_platform = h700;
                } else if(exactMatch("rgcubexx", device)) {
                    m_vendor = Anbernic;
                    m_model = RGCubeXX;
                    m_platform = h700;
                }
            }
        }

        Vendor getVendor() const { return m_vendor; }
        Model getModel() const { return m_model; }
        Platform getPlatform() const { return m_platform; }

        bool hasColorTemperature() const {
            return m_platform == tg5040 || m_platform == h700;
        }

        // the H700 disp driver doesn't support the enhance_* sysfs nodes,
        // so contrast/saturation/exposure are hidden there
        bool hasContrastSaturation() const {
            return m_platform == my355 || m_platform == tg5040;
        }

        bool hasExposure() const {
            return m_platform == tg5040;
        }

        bool hasDisplayCal() const {
            return m_platform == tg5040 || m_platform == h700;
        }

        bool hasActiveCooling() const {
            return m_platform == tg5050;
        }

        bool hasMuteToggle() const {
            return m_platform == tg5050 || m_platform == tg5040;
        }

        bool hasAnalogSticks() const {
            return m_model == SmartPro || m_model == SmartProS || m_model == BrickPro
                || m_model == RG40XXV || m_model == RG40XXH || m_model == RGCubeXX
                || m_model == RG34XXSP || m_model == RG35XXH || m_model == RG35XXPRO;
        }

        bool hasWifi() const {
            return m_platform == tg5050 || m_platform == tg5040 || m_platform == my355 || m_platform == h700;
        }

        bool hasBluetooth() const {
            return m_platform == tg5050 || m_platform == tg5040 || m_platform == my355 || m_platform == h700;
        }

    private:
        Vendor m_vendor = Unknown;
        Model m_model = UnknownModel;
        Platform m_platform = UnknownPlatform;
    };
}
int main(int argc, char *argv[])
{
    try
    {
        DeviceInfo deviceInfo;

        char version[128];
        PLAT_getOsVersionInfo(version, 128);
        LOG_info("This is stock OS version %s\n", version);
        InitSettings();

        PWR_setCPUSpeed(CPU_SPEED_AUTO);

        Context ctx = {0};
        ctx.dirty = 1;
        ctx.show_setting = 0;
        ctx.screen = GFX_init(MODE_MAIN);
        on_off = {TR("Off", "Désactivé"), TR("On", "Activé")};
        if (CFG_getLanguage() == 1) {
            screen_timeout_labels[0] = "Jamais";
            scaling_strings = {"Plein écran", "Adapter", "Remplir"};
            progress_duration_labels[0] = "Désactivé";
            transition_mode_labels = {"Désactivé", "Rapide", "Doux"};
            curtain_opacity_labels[0] = "Désactivé";
            input_prompt_style_labels = {"Texte", "ABXY", "Directions", "Formes"};
            ra_sort_labels = {"Débloqués d’abord", "Ordre d’affichage (début)", "Ordre d’affichage (fin)",
                "Plus obtenus", "Moins obtenus", "Plus de points", "Moins de points",
                "Titre (A-Z)", "Titre (Z-A)", "Type (croissant)", "Type (décroissant)"};
        }

        PAD_init();
        PWR_init();
        TIME_init();

        signal(SIGINT, sigHandler);
        signal(SIGTERM, sigHandler);

        char timezones[MAX_TIMEZONES][MAX_TZ_LENGTH];
        int tz_count = 0;
        TIME_getTimezones(timezones, &tz_count);

        int was_online = PWR_isOnline();
        int had_bt = PLAT_btIsConnected();

        std::vector<std::any> tz_values;
        std::vector<std::string> tz_labels;
        for (int i = 0; i < tz_count; ++i) {
            //LOG_info("Timezone: %s\n", timezones[i]);
            tz_values.push_back(std::string(timezones[i]));
            // Todo: beautify, remove underscores and so on
            tz_labels.push_back(std::string(timezones[i]));
        }

        // Factory helpers to avoid repeating identical lambda boilerplate for each picker.
        // Editing an individual color detaches from any predefined palette ("Custom").
        auto makeColorSetter = [](int id) -> ValueSetCallback {
            return [id](const std::any &v){ CFG_setColor(id, std::any_cast<uint32_t>(v)); CFG_clearPalette(); };
        };
        auto makeColorOpener = [](ColorPickerMenu *picker, int id, std::string name) -> MenuListCallback {
            return [picker, id, name](AbstractMenuItem &item) -> InputReactionHint {
                picker->reset(CFG_getColor(id), buildColorPresets(id), name);
                return DeferToSubmenu(item);
            };
        };
        auto makeColorGetter = [](int id) -> ValueGetCallback {
            return [id]() -> std::any { return CFG_getColor(id); };
        };
        auto makeColorResetter = [](int id, uint32_t defaultColor) -> ValueResetCallback {
            return [id, defaultColor]() { CFG_setColor(id, defaultColor); CFG_clearPalette(); };
        };

        // Pre-create one RGBA picker per color setting (reused across opens)
        std::vector<std::unique_ptr<ColorPickerMenu>> pickers;
        pickers.reserve(std::size(g_colorDefs));
        for (const auto &def : g_colorDefs)
            pickers.push_back(std::make_unique<ColorPickerMenu>(
                CFG_getColor(def.id), makeColorSetter(def.id), buildColorPresets(def.id), colorName(def)));

        // Build color MenuItems (loop order = g_colorDefs order = display order)
        std::vector<AbstractMenuItem *> colorMenuItems;
        colorMenuItems.reserve(std::size(g_colorDefs));
        for (int i = 0; i < (int)std::size(g_colorDefs); i++)
        {
            const auto &def = g_colorDefs[i];
            ColorPickerMenu *picker = pickers[i].get();
            colorMenuItems.push_back(new MenuItem{
                ListItemType::Color, colorName(def), colorDesc(def), colors, color_strings,
                makeColorGetter(def.id),
                makeColorSetter(def.id),
                makeColorResetter(def.id, def.defaultColor),
                makeColorOpener(picker, def.id, colorName(def)), picker});
        }

        std::vector<AbstractMenuItem *> appearanceItems;
        std::vector<std::string> backgrounds;
        if (DIR *dir = opendir(SDCARD_PATH "/Backgrounds")) {
            while (struct dirent *ent = readdir(dir)) {
                std::string name(ent->d_name);
                if (name.empty() || name[0] == '.' || name.size() > 200 ||
                    name.find_first_of("/\\\r\n") != std::string::npos) continue;
                bool safe = std::all_of(name.begin(), name.end(), [](unsigned char c) { return c >= 32 && c != 127; });
                auto dot = name.rfind('.');
                if (!safe || dot == std::string::npos) continue;
                std::string ext = name.substr(dot);
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
                if (ext != ".png" && ext != ".jpg" && ext != ".jpeg") continue;
                std::string path = std::string(SDCARD_PATH "/Backgrounds/") + name;
                struct stat st;
                if (stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode)) backgrounds.push_back(name);
            }
            closedir(dir);
        }
        std::sort(backgrounds.begin(), backgrounds.end());
        // Keep a missing selection visible so it can still be reset.
        std::string selectedBackground = CFG_getBackgroundFile();
        if (!selectedBackground.empty() && std::find(backgrounds.begin(), backgrounds.end(), selectedBackground) == backgrounds.end())
            backgrounds.push_back(selectedBackground);
        std::vector<std::any> backgroundValues = {std::string()};
        std::vector<std::string> backgroundLabels = {TR("Default", "Par défaut")};
        for (const auto &name : backgrounds) { backgroundValues.push_back(name); backgroundLabels.push_back(name); }
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Main menu background", "Fond du menu principal"),
            TR("Images in /Backgrounds on the SD card. Folder backgrounds take priority.", "Images dans /Backgrounds sur la carte SD. Les fonds de dossier sont prioritaires."),
            backgroundValues, backgroundLabels,
            []() -> std::any { return std::string(CFG_getBackgroundFile()); },
            [](const std::any &value) { CFG_setBackgroundFile(std::any_cast<std::string>(value).c_str()); },
            []() { CFG_setBackgroundFile(""); }});
        auto fonts = enumerateFonts();
        std::vector<std::any> font_values;
        std::vector<std::string> font_labels;
        for (const auto &f : fonts) {
            font_values.push_back(f.filename);
            font_labels.push_back(f.label);
        }
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Font", "Police"), TR("Font for UI text; unsupported language characters use the default font.", "Police de l’interface ; la police par défaut est utilisée si la langue manque."), font_values, font_labels,
            []() -> std::any { return std::string(CFG_getFontFile()); },
            [](const std::any &value) { CFG_setFontFile(std::any_cast<std::string>(value).c_str()); },
            []() { CFG_setFontFile(CFG_DEFAULT_FONT_FILE); }});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Font size", "Taille de police"),
            TR("Text size as a percentage of the default.", "Taille du texte en pourcentage de la taille normale."),
            {80, 90, 100, 110, 120}, {"80%", "90%", "100%", "110%", "120%"},
            []() -> std::any { return CFG_getFontSizePercent(); },
            [](const std::any &value) { CFG_setFontSizePercent(std::any_cast<int>(value)); },
            []() { CFG_setFontSizePercent(CFG_DEFAULT_FONT_SIZE_PERCENT); }});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Font style", "Style de police"), TR("The style to render the UI font (e.g. bold)", "Style de la police (par exemple, gras)"), std::vector<std::any>{0, 1}, std::vector<std::string>{"Normal", TR("Bold", "Gras")},
            []() -> std::any { return CFG_getFontStyle(); },
            [](const std::any &value) { CFG_setFontStyle(std::any_cast<int>(value)); },
            []() { CFG_setFontStyle(CFG_DEFAULT_FONT_STYLE); }});
        appearanceItems.push_back(buildPaletteMenuItem());
        for (auto *item : colorMenuItems)
            appearanceItems.push_back(item);
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show battery percentage", "Afficher le pourcentage de batterie"), TR("Show battery level as percent in the status pill", "Afficher le niveau de batterie en pourcentage"), {false, true}, on_off,
            []() -> std::any { return CFG_getShowBatteryPercent(); },
            [](const std::any &value) { CFG_setShowBatteryPercent(std::any_cast<bool>(value)); },
            []() { CFG_setShowBatteryPercent(CFG_DEFAULT_SHOWBATTERYPERCENT);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show menu animations", "Animations des menus"), TR("Enable or disable menu animations", "Activer ou désactiver les animations des menus"), {false, true}, on_off,
            []() -> std::any{ return CFG_getMenuAnimations(); },
            [](const std::any &value) { CFG_setMenuAnimations(std::any_cast<bool>(value)); },
            []() { CFG_setMenuAnimations(CFG_DEFAULT_SHOWMENUANIMATIONS);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Menu transitions", "Transitions des menus"), TR("Style of animated transition when navigating menus", "Style de transition entre les menus"), transition_mode_values, transition_mode_labels,
            []() -> std::any { return CFG_getMenuTransitions(); },
            [](const std::any &value) { CFG_setMenuTransitions(std::any_cast<int>(value)); },
            []() { CFG_setMenuTransitions(CFG_DEFAULT_SHOWMENUTRANSITIONS); }});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Game art corner radius", "Arrondi des illustrations"), TR("Set the radius for the rounded corners of game art", "Arrondi des coins des illustrations"), 0, 24, "px",
            []() -> std::any{ return CFG_getThumbnailRadius(); },
            [](const std::any &value) { CFG_setThumbnailRadius(std::any_cast<int>(value)); },
            []() { CFG_setThumbnailRadius(CFG_DEFAULT_THUMBRADIUS);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Game art width", "Largeur des illustrations"), TR("Set the percentage of screen width used for game art.\nUI elements might overrule this to avoid clipping.", "Pourcentage de largeur réservé aux illustrations.\nL’interface peut le réduire pour éviter les débordements."),
            5, 100, "%",
            []() -> std::any{ return (int)(CFG_getGameArtWidth() * 100); },
            [](const std::any &value) { CFG_setGameArtWidth((double)std::any_cast<int>(value) / 100.0); },
            []() { CFG_setGameArtWidth(CFG_DEFAULT_GAMEARTWIDTH);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show folder names at root", "Noms des dossiers à la racine"), TR("Show folder names at root directory", "Afficher les noms des dossiers à la racine"), {false, true}, on_off,
            []() -> std::any { return CFG_getShowFolderNamesAtRoot(); },
            [](const std::any &value) { CFG_setShowFolderNamesAtRoot(std::any_cast<bool>(value)); },
            []() { CFG_setShowFolderNamesAtRoot(CFG_DEFAULT_SHOWFOLDERNAMESATROOT);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show Recents", "Afficher les jeux récents"), TR("Show \"Recently Played\" menu entry in game list.", "Afficher les jeux récents dans la liste."), {false, true}, on_off,
            []() -> std::any { return CFG_getShowRecents(); },
            [](const std::any &value) { CFG_setShowRecents(std::any_cast<bool>(value)); },
            []() { CFG_setShowRecents(CFG_DEFAULT_SHOWRECENTS);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show Tools", "Afficher les outils"), TR("Show \"Tools\" menu entry in game list.", "Afficher les outils dans la liste."), {false, true}, on_off,
            []() -> std::any { return CFG_getShowTools(); },
            [](const std::any &value) { CFG_setShowTools(std::any_cast<bool>(value)); },
            []() { CFG_setShowTools(CFG_DEFAULT_SHOWTOOLS);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Main menu layout", "Disposition du menu principal"),
            TR("Choose the classic launcher or a redesigned layout. Restart the launcher to apply.", "Choisir le menu classique ou une nouvelle disposition. Redémarrer le menu pour appliquer."),
            {0, 1, 2, 3, 4}, {TR("Classic", "Classique"), TR("List", "Liste"), TR("Grid", "Grille"), "Carousel", TR("Backdrop", "Fond")},
            []() -> std::any { return CFG_getMenuLayout(); },
            [](const std::any &value) { CFG_setMenuLayout(std::any_cast<int>(value)); },
            []() { CFG_setMenuLayout(0); }});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show game art", "Afficher les illustrations"), TR("Show game artwork in the main menu", "Afficher les illustrations dans le menu principal"), {false, true}, on_off,
            []() -> std::any { return CFG_getShowGameArt(); },
            [](const std::any &value) { CFG_setShowGameArt(std::any_cast<bool>(value)); },
            []() { CFG_setShowGameArt(CFG_DEFAULT_SHOWGAMEART);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Use folder background for ROMs", "Fond du dossier pour les ROM"), TR("If enabled, used the emulator background image. Otherwise uses the default.", "Utiliser le fond de l’émulateur plutôt que le fond par défaut."), {false, true}, on_off,
            []() -> std::any { return CFG_getRomsUseFolderBackground(); },
            [](const std::any &value) { CFG_setRomsUseFolderBackground(std::any_cast<bool>(value)); },
            []() { CFG_setRomsUseFolderBackground(CFG_DEFAULT_ROMSUSEFOLDERBACKGROUND);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Show Quickswitcher UI", "Interface de changement rapide"), TR("Show/hide Quickswitcher UI elements.\nWhen hidden, will only draw background images.", "Afficher ou masquer les éléments du changement rapide.\nSi masqués, seuls les fonds sont affichés."), {false, true}, on_off,
            []() -> std::any{ return CFG_getShowQuickswitcherUI(); },
            [](const std::any &value){ CFG_setShowQuickswitcherUI(std::any_cast<bool>(value)); },
            []() { CFG_setShowQuickswitcherUI(CFG_DEFAULT_SHOWQUICKWITCHERUI);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Game switcher games", "Jeux du sélecteur"),
            TR("Choose resumable games or all recent games.", "Afficher les jeux reprenables ou tous les jeux récents."),
            {false, true}, {TR("Resumable only", "Reprenables seulement"), TR("All recent games", "Tous les jeux récents")},
            []() -> std::any { return CFG_getSwitcherAllRecents(); },
            [](const std::any &value) { CFG_setSwitcherAllRecents(std::any_cast<bool>(value)); },
            []() { CFG_setSwitcherAllRecents(CFG_DEFAULT_SWITCHER_ALL_RECENTS); }});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Game switcher curtain opacity", "Opacité du voile"), TR("Show/hide curtain overlay. Helps UI elements to \nstand out when using transparent backgrounds.", "Afficher un voile pour améliorer la lisibilité\navec les fonds transparents."), curtain_opacity_values, curtain_opacity_labels,
            []() -> std::any{ return CFG_getGameSwitcherCurtain(); },
            [](const std::any &value){ CFG_setGameSwitcherCurtain(std::any_cast<int>(value)); },
            []() { CFG_setGameSwitcherCurtain(CFG_DEFAULT_GAMESWITCHER_CURTAIN);}});
        appearanceItems.push_back(new MenuItem{ListItemType::Generic, TR("Input prompt style", "Style des boutons affichés"), TR("Select the style of input prompts.", "Choisir le style des indications de boutons."), input_prompt_style_values, input_prompt_style_labels,
            []() -> std::any{ return CFG_getInputPromptStyle(); },
            [](const std::any &value){ CFG_setInputPromptStyle(std::any_cast<int>(value)); },
            []() { CFG_setInputPromptStyle(CFG_DEFAULT_INPUT_PROMPT_STYLE);}});
        // not needed anymore
        // new MenuItem{ListItemType::Generic, TR("Game switcher scaling", "Mise à l’échelle des aperçus"), TR("The scaling algorithm used to display the savegame image.", "Mise à l’échelle de l’image de sauvegarde."), scaling, scaling_strings, []() -> std::any
        // { return CFG_getGameSwitcherScaling(); },
        // [](const std::any &value)
        // { CFG_setGameSwitcherScaling(std::any_cast<int>(value)); },
        // []() { CFG_setGameSwitcherScaling(CFG_DEFAULT_GAMESWITCHERSCALING);}},
        appearanceItems.push_back(new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu});
        auto *appearanceMenu = new MenuList(MenuItemType::Fixed, TR("Appearance", "Apparence"), std::move(appearanceItems));

        std::vector<AbstractMenuItem*> displayItems = {
            new MenuItem{ListItemType::Generic, TR("Brightness", "Luminosité"), TR("Display brightness (0 to 10)", "Luminosité de l’écran (0 à 10)"), 0, 10, "",[]() -> std::any
            { return GetBrightness(); }, [](const std::any &value)
            { SetBrightness(std::any_cast<int>(value)); },
            []() { SetBrightness(SETTINGS_DEFAULT_BRIGHTNESS);}},

        };

        displayItems.push_back(new MenuItem{ListItemType::Generic,
            TR("Select + volume brightness", "Luminosité : Select + volume"),
            TR("Use Select + volume for brightness instead of color temperature.", "Select + volume règle la luminosité au lieu de la température des couleurs."),
            {false, true}, on_off,
            []() -> std::any { return CFG_getSelectVolumeBrightness(); },
            [](const std::any &value) { CFG_setSelectVolumeBrightness(std::any_cast<bool>(value)); },
            []() { CFG_setSelectVolumeBrightness(CFG_DEFAULT_SELECT_VOLUME_BRIGHTNESS); }});

        if(deviceInfo.hasColorTemperature())
        {
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Color temperature", "Température des couleurs"), TR("Color temperature (0 to 40)", "Température des couleurs (0 à 40)"), 0, 40, "",[]() -> std::any
                { return GetColortemp(); }, [](const std::any &value)
                { SetColortemp(std::any_cast<int>(value)); },
                []() { SetColortemp(SETTINGS_DEFAULT_COLORTEMP);}});
        }

        if(deviceInfo.hasContrastSaturation())
        {
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Contrast", "Contraste"), TR("Contrast enhancement (-4 to 5)", "Réglage du contraste (-4 à 5)"), -4, 5, "",[]() -> std::any
                { return GetContrast(); }, [](const std::any &value)
                { SetContrast(std::any_cast<int>(value)); },
                []() { SetContrast(SETTINGS_DEFAULT_CONTRAST);}});
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Saturation", "Saturation"), TR("Saturation enhancement (-5 to 5)", "Réglage de la saturation (-5 à 5)"), -5, 5, "",[]() -> std::any
                { return GetSaturation(); }, [](const std::any &value)
                { SetSaturation(std::any_cast<int>(value)); },
                []() { SetSaturation(SETTINGS_DEFAULT_SATURATION);}});
        }

        if(deviceInfo.hasExposure())
        {
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Exposure", "Exposition"), TR("Exposure enhancement (-4 to 5)", "Réglage de l’exposition (-4 à 5)"), -4, 5, "",[]() -> std::any
                { return GetExposure(); }, [](const std::any &value)
                { SetExposure(std::any_cast<int>(value)); },
                []() { SetExposure(SETTINGS_DEFAULT_EXPOSURE);}});
        }
        if(deviceInfo.hasDisplayCal())
        {
            const DisplayCalDefaults defaultDisplayCal = DisplayCal_getDefaultSettings(
                deviceInfo.getModel() == DeviceInfo::Brick ? DISPLAYCAL_PRESET_BRICK :
                deviceInfo.getModel() == DeviceInfo::BrickPro ? DISPLAYCAL_PRESET_BRICKPRO :
                deviceInfo.getModel() == DeviceInfo::SmartPro ? DISPLAYCAL_PRESET_SMARTPRO :
                deviceInfo.getModel() == DeviceInfo::RG28XX ? DISPLAYCAL_PRESET_RG28XX :
                deviceInfo.getModel() == DeviceInfo::RG34XX ? DISPLAYCAL_PRESET_RG34XX :
                deviceInfo.getModel() == DeviceInfo::RG34XXSP ? DISPLAYCAL_PRESET_RG34XXSP :
                deviceInfo.getModel() == DeviceInfo::RGSP ? DISPLAYCAL_PRESET_RGSP :
                deviceInfo.getModel() == DeviceInfo::RG35XXPlus ? DISPLAYCAL_PRESET_RG35XXPLUS :
                deviceInfo.getModel() == DeviceInfo::RG35XXH ? DISPLAYCAL_PRESET_RG35XXH :
                deviceInfo.getModel() == DeviceInfo::RG35XXSP ? DISPLAYCAL_PRESET_RG35XXSP :
                deviceInfo.getModel() == DeviceInfo::RG35XXPRO ? DISPLAYCAL_PRESET_RG35XXPRO :
                deviceInfo.getModel() == DeviceInfo::RG40XXH ? DISPLAYCAL_PRESET_RG40XXH :
                deviceInfo.getModel() == DeviceInfo::RG40XXV ? DISPLAYCAL_PRESET_RG40XXV :
                deviceInfo.getModel() == DeviceInfo::RGCubeXX ? DISPLAYCAL_PRESET_RGCUBEXX :
                DISPLAYCAL_PRESET_DEFAULT);
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("White point correction", "Correction du point blanc"), TR("Corrects the display white point to better match the \nsRGB standard, at the expense of some peak brightness.", "Corriger le point blanc selon la norme sRGB,\nau prix d’une luminosité maximale réduite."), {false, true}, on_off, []() -> std::any
                { return GetDisplayCalEnabled() != 0; }, [](const std::any &value)
                { SetDisplayCalEnabled(std::any_cast<bool>(value)); },
                [defaultDisplayCal]() { SetDisplayCalEnabled(defaultDisplayCal.enabled); }});
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Red gain", "Gain rouge"), TR("White point correction red channel gain (0 to 200)", "Gain rouge du point blanc (0 à 200)"), DISPLAYCAL_GAIN_MIN, DISPLAYCAL_GAIN_MAX, "", []() -> std::any
                { return GetDisplayCalRedGain(); }, [](const std::any &value)
                { SetDisplayCalRedGain(std::any_cast<int>(value)); },
                [defaultDisplayCal]() { SetDisplayCalRedGain(defaultDisplayCal.red_gain); }});
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Green gain", "Gain vert"), TR("White point correction green channel gain (0 to 200)", "Gain vert du point blanc (0 à 200)"), DISPLAYCAL_GAIN_MIN, DISPLAYCAL_GAIN_MAX, "", []() -> std::any
                { return GetDisplayCalGreenGain(); }, [](const std::any &value)
                { SetDisplayCalGreenGain(std::any_cast<int>(value)); },
                [defaultDisplayCal]() { SetDisplayCalGreenGain(defaultDisplayCal.green_gain); }});
            displayItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Blue gain", "Gain bleu"), TR("White point correction blue channel gain (0 to 200)", "Gain bleu du point blanc (0 à 200)"), DISPLAYCAL_GAIN_MIN, DISPLAYCAL_GAIN_MAX, "", []() -> std::any
                { return GetDisplayCalBlueGain(); }, [](const std::any &value)
                { SetDisplayCalBlueGain(std::any_cast<int>(value)); },
                [defaultDisplayCal]() { SetDisplayCalBlueGain(defaultDisplayCal.blue_gain); }});
        }
        displayItems.push_back(
            new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu});

        auto displayMenu = new MenuList(MenuItemType::Fixed, TR("Display", "Affichage"), displayItems);

        std::vector<AbstractMenuItem*> systemItems = {
            new MenuItem{ListItemType::Generic, "Language / Langue", "Restart Settings / Redémarrer les paramètres",
                {0, 1, 2, 3, 4, 5, 6, 7}, {"English", "Français", "Español (partial)", "Italiano (partial)", "Magyar (partial)", "Português BR (partial)", "Українська (partial)", "Deutsch (partial)"}, []() -> std::any { return CFG_getLanguage(); },
                [](const std::any &value) { CFG_setLanguage(std::any_cast<int>(value)); CFG_sync(); },
                []() { CFG_setLanguage(0); CFG_sync(); }},
            new MenuItem{ListItemType::Generic, TR("Volume", "Volume"), TR("Speaker volume", "Volume du haut-parleur"),
            {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20},
            {TR("Muted", "Muet"), "5%","10%","15%","20%","25%","30%","35%","40%","45%","50%","55%","60%","65%","70%","75%","80%","85%","90%","95%","100%"},
            []() -> std::any{ return GetVolume(); }, [](const std::any &value)
            { SetVolume(std::any_cast<int>(value)); },
            []() { SetVolume(SETTINGS_DEFAULT_VOLUME);}},
            new MenuItem{ListItemType::Generic, TR("Screen timeout", "Extinction de l’écran"), TR("Period of inactivity before screen turns off (0-600s)", "Délai avant extinction de l’écran (0 à 600 s)"), screen_timeout_secs, screen_timeout_labels, []() -> std::any
            { return CFG_getScreenTimeoutSecs(); }, [](const std::any &value)
            { CFG_setScreenTimeoutSecs(std::any_cast<uint32_t>(value)); },
            []() { CFG_setScreenTimeoutSecs(CFG_DEFAULT_SCREENTIMEOUTSECS);}},
            new MenuItem{ListItemType::Generic, TR("Suspend timeout", "Mise en veille"), TR("Time before device goes to sleep after screen is off (5-600s)", "Délai de veille après extinction de l’écran (5 à 600 s)"), sleep_timeout_secs, sleep_timeout_labels, []() -> std::any
            { return CFG_getSuspendTimeoutSecs(); }, [](const std::any &value)
            { CFG_setSuspendTimeoutSecs(std::any_cast<uint32_t>(value)); },
            []() { CFG_setSuspendTimeoutSecs(CFG_DEFAULT_SUSPENDTIMEOUTSECS);}},
            new MenuItem{ListItemType::Generic, TR("Haptic feedback", "Retour haptique"), TR("Enable or disable haptic feedback on certain actions in the OS", "Activer ou désactiver le retour haptique du système"), {false, true}, on_off, []() -> std::any
            { return CFG_getHaptics(); }, [](const std::any &value)
            { CFG_setHaptics(std::any_cast<bool>(value)); },
            []() { CFG_setHaptics(CFG_DEFAULT_HAPTICS);}},
            new MenuItem{ListItemType::Generic, TR("Default view", "Vue par défaut"), TR("The initial view to show on boot", "Vue affichée au démarrage"),
            {(int)SCREEN_GAMELIST, (int)SCREEN_GAMESWITCHER, (int)SCREEN_QUICKMENU},
            {TR("Content List", "Liste des jeux"),TR("Game Switcher", "Changement de jeu"),TR("Quick Menu", "Menu rapide")},
            []() -> std::any { return CFG_getDefaultView(); },
            [](const std::any &value){ CFG_setDefaultView(std::any_cast<int>(value)); },
            []() { CFG_setDefaultView(CFG_DEFAULT_VIEW);}},
            new MenuItem{ListItemType::Generic, TR("Show 24h time format", "Format 24 heures"), TR("Show clock in the 24hrs time format", "Afficher l’heure au format 24 heures"), {false, true}, on_off, []() -> std::any
            { return CFG_getClock24H(); },
            [](const std::any &value)
            { CFG_setClock24H(std::any_cast<bool>(value)); },
            []() { CFG_setClock24H(CFG_DEFAULT_CLOCK24H);}},
            new MenuItem{ListItemType::Generic, TR("Show clock", "Afficher l’horloge"), TR("Show clock in the status pill", "Afficher l’horloge dans la barre d’état"), {false, true}, on_off, []() -> std::any
            { return CFG_getShowClock(); },
            [](const std::any &value)
            { CFG_setShowClock(std::any_cast<bool>(value)); },
            []() { CFG_setShowClock(CFG_DEFAULT_SHOWCLOCK);}},
            new MenuItem{ListItemType::Generic, TR("Set time and date automatically", "Date et heure automatiques"), TR("Automatically adjust system time\nwith NTP (requires internet access)", "Régler automatiquement l’heure par NTP\n(nécessite une connexion Internet)"), {false, true}, on_off, []() -> std::any
            { return TIME_getNetworkTimeSync(); }, [](const std::any &value)
            { TIME_setNetworkTimeSync(std::any_cast<bool>(value)); },
            []() { TIME_setNetworkTimeSync(false);}}, // default from stock
            new MenuItem{ListItemType::Generic, TR("Time zone", "Fuseau horaire"), TR("Your time zone", "Votre fuseau horaire"), tz_values, tz_labels, []() -> std::any
            { return std::string(TIME_getCurrentTimezone()); }, [](const std::any &value)
            { TIME_setCurrentTimezone(std::any_cast<std::string>(value).c_str()); },
            []() { TIME_setCurrentTimezone("Asia/Shanghai");}}, // default from Stock
            new MenuItem{ListItemType::Generic, TR("Save format", "Format des sauvegardes"), TR("The save format to use.\nMinUI: Game.gba.sav, Retroarch: Game.srm, Generic: Game.sav", "Format des sauvegardes.\nMinUI : Game.gba.sav, RetroArch : Game.srm, générique : Game.sav"),
            {(int)SAVE_FORMAT_SAV, (int)SAVE_FORMAT_SRM, (int)SAVE_FORMAT_SRM_UNCOMPRESSED, (int)SAVE_FORMAT_GEN},
            {TR("MinUI (default)", "MinUI (défaut)"), TR("Retroarch (compressed)", "RetroArch (compressé)"), TR("Retroarch (uncompressed)", "RetroArch (non compressé)"), TR("Generic", "Générique")}, []() -> std::any
            { return CFG_getSaveFormat(); }, [](const std::any &value)
            { CFG_setSaveFormat(std::any_cast<int>(value)); },
            []() { CFG_setSaveFormat(CFG_DEFAULT_SAVEFORMAT);}},
            new MenuItem{ListItemType::Generic, TR("Save state format", "Format des états de sauvegarde"), TR("The save state format to use. MinUI: Game.st0, \nRetroarch-ish: Game.state.0, Retroarch: Game.state0", "Format des états : MinUI : Game.st0,\nRetroArch : Game.state0 ou Game.state.0"),
            {(int)STATE_FORMAT_SAV, (int)STATE_FORMAT_SRM_EXTRADOT, (int)STATE_FORMAT_SRM_UNCOMRESSED_EXTRADOT, (int)STATE_FORMAT_SRM, (int)STATE_FORMAT_SRM_UNCOMRESSED},
            {TR("MinUI (default)", "MinUI (défaut)"), TR("Retroarch-ish (compressed)", "Type RetroArch (compressé)"), TR("Retroarch-ish (uncompressed)", "Type RetroArch (non compressé)"), TR("Retroarch (compressed)", "RetroArch (compressé)"), TR("Retroarch (uncompressed)", "RetroArch (non compressé)")}, []() -> std::any
            { return CFG_getStateFormat(); }, [](const std::any &value)
            { CFG_setStateFormat(std::any_cast<int>(value)); },
            []() { CFG_setStateFormat(CFG_DEFAULT_STATEFORMAT);}},
            new MenuItem{ListItemType::Generic, TR("Use extracted file name", "Utiliser le nom extrait"), TR("Use the extracted file name instead of the archive name.\nOnly applies to cores that do not handle archives natively", "Utiliser le nom du fichier extrait plutôt que celui de l’archive.\nPour les cœurs ne gérant pas les archives."), {false, true}, on_off,
            []() -> std::any{ return CFG_getUseExtractedFileName(); },
            [](const std::any &value){ CFG_setUseExtractedFileName(std::any_cast<bool>(value)); },
            []() { CFG_setUseExtractedFileName(CFG_DEFAULT_EXTRACTEDFILENAME);}}
        };

        if(deviceInfo.getPlatform() == DeviceInfo::tg5040)
        {
            systemItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Safe poweroff", "Arrêt sécurisé"), TR("Bypasses the stock shutdown procedure to avoid the \"limbo bug\".\nInstructs the PMIC directly to soft disconnect the battery.", "Contourner la procédure d’arrêt d’origine pour éviter le blocage.\nDéconnecte la batterie via le contrôleur d’alimentation."), {false, true}, on_off,
                []() -> std::any { return CFG_getPowerOffProtection(); },
                [](const std::any &value) { CFG_setPowerOffProtection(std::any_cast<bool>(value)); },
                []() { CFG_setPowerOffProtection(CFG_DEFAULT_POWEROFFPROTECTION); }}
            );
        }

        if(deviceInfo.getPlatform() == DeviceInfo::tg5040 || deviceInfo.getPlatform() == DeviceInfo::h700)
        {
            systemItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Keep awake over USB", "Rester actif en USB"), TR("Prevent screen-off and sleep while connected to a\ncomputer as a USB device (not just charging).", "Empêcher la veille en cas de connexion USB\nà un ordinateur (hors simple recharge)."), {false, true}, on_off,
                []() -> std::any { return CFG_getKeepAwakeWhenUSB(); },
                [](const std::any &value) { CFG_setKeepAwakeWhenUSB(std::any_cast<bool>(value)); },
                []() { CFG_setKeepAwakeWhenUSB(CFG_DEFAULT_KEEPAWAKEWHENUSB); }}
            );
        }

        if(deviceInfo.hasActiveCooling())
        {
            systemItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Fan Speed", "Vitesse du ventilateur"), TR("Select the fan speed percentage (Quiet/Normal/Performance or 0-100%)", "Choisir la vitesse du ventilateur (profil ou 0 à 100 %)"),
                {-3,-2,-1,0,10,20,30,40,50,60,70,80,90,100}, {"Performance","Normal",TR("Quiet", "Silencieux"),"0%","10%","20%","30%","40%","50%","60%","70%","80%","90%","100%"},
                []() -> std::any { return GetFanSpeed(); },
                [](const std::any &value){ SetFanSpeed(std::any_cast<int>(value)); },
                []() { SetFanSpeed(SETTINGS_DEFAULT_FAN_SPEED); }}
            );
        }

        systemItems.push_back(
            new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu});

        auto systemMenu = new MenuList(MenuItemType::Fixed, TR("System", "Système"), systemItems);

        std::vector<AbstractMenuItem*> muteItems =
        {
            new MenuItem{ListItemType::Generic, TR("Volume when toggled", "Volume en mode FN"), TR("Speaker volume (0-20)", "Volume du haut-parleur (0 à 20)"),
            {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20},
            {TR("Unchanged", "Inchangé"), TR("Muted", "Muet"), "5%","10%","15%","20%","25%","30%","35%","40%","45%","50%","55%","60%","65%","70%","75%","80%","85%","90%","95%","100%"},
            []() -> std::any { return GetMutedVolume(); },
            [](const std::any &value) { SetMutedVolume(std::any_cast<int>(value)); },
            []() { SetMutedVolume(0); }},
            new MenuItem{ListItemType::Generic, TR("FN switch disables LED", "FN désactive les LED"), TR("Switch will also disable LEDs", "L’interrupteur désactive aussi les LED"), {false, true}, on_off,
            []() -> std::any { return CFG_getMuteLEDs(); },
            [](const std::any &value) { CFG_setMuteLEDs(std::any_cast<bool>(value)); },
            []() { CFG_setMuteLEDs(CFG_DEFAULT_MUTELEDS); }},
            new MenuItem{ListItemType::Generic, TR("Brightness when toggled", "Luminosité en mode FN"), TR("Display brightness (0 to 10)", "Luminosité de l’écran (0 à 10)"),
            {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, 0,1,2,3,4,5,6,7,8,9,10},
            {TR("Unchanged", "Inchangé"),"0","1","2","3","4","5","6","7","8","9","10"},
            []() -> std::any { return GetMutedBrightness(); }, [](const std::any &value)
            { SetMutedBrightness(std::any_cast<int>(value)); },
            []() { SetMutedBrightness(SETTINGS_DEFAULT_MUTE_NO_CHANGE);}},
        };

        if(deviceInfo.hasMuteToggle())
        {
            if(deviceInfo.hasColorTemperature()) {
                muteItems.push_back(
                    new MenuItem{ListItemType::Generic, TR("Color temperature when toggled", "Température en mode FN"), TR("Color temperature (0 to 40)", "Température des couleurs (0 à 40)"),
                    {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40},
                    {TR("Unchanged", "Inchangé"),"0","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16","17","18","19","20","21","22","23","24","25","26","27","28","29","30","31","32","33","34","35","36","37","38","39","40"},
                    []() -> std::any{ return GetMutedColortemp(); }, [](const std::any &value)
                    { SetMutedColortemp(std::any_cast<int>(value)); },
                    []() { SetMutedColortemp(SETTINGS_DEFAULT_MUTE_NO_CHANGE);}}
                );
            }
            if(deviceInfo.hasContrastSaturation()) {
                muteItems.insert(muteItems.end(), {
                    new MenuItem{ListItemType::Generic, TR("Contrast when toggled", "Contraste en mode FN"), TR("Contrast enhancement (-4 to 5)", "Réglage du contraste (-4 à 5)"),
                    {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, -4,-3,-2,-1,0,1,2,3,4,5},
                    {TR("Unchanged", "Inchangé"),"-4","-3","-2","-1","0","1","2","3","4","5"},
                    []() -> std::any  { return GetMutedContrast(); }, [](const std::any &value)
                    { SetMutedContrast(std::any_cast<int>(value)); },
                    []() { SetMutedContrast(SETTINGS_DEFAULT_MUTE_NO_CHANGE);}},
                    new MenuItem{ListItemType::Generic, TR("Saturation when toggled", "Saturation en mode FN"), TR("Saturation enhancement (-5 to 5)", "Réglage de la saturation (-5 à 5)"),
                    {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, -5,-4,-3,-2,-1,0,1,2,3,4,5},
                    {TR("Unchanged", "Inchangé"),"-5","-4","-3","-2","-1","0","1","2","3","4","5"},
                    []() -> std::any{ return GetMutedSaturation(); }, [](const std::any &value)
                    { SetMutedSaturation(std::any_cast<int>(value)); },
                    []() { SetMutedSaturation(SETTINGS_DEFAULT_MUTE_NO_CHANGE);}}}
                );
            }
            if(deviceInfo.hasExposure()) {
                muteItems.push_back(
                    new MenuItem{ListItemType::Generic, TR("Exposure when toggled", "Exposition en mode FN"), TR("Exposure enhancement (-4 to 5)", "Réglage de l’exposition (-4 à 5)"),
                    {(int)SETTINGS_DEFAULT_MUTE_NO_CHANGE, -4,-3,-2,-1,0,1,2,3,4,5},
                    {TR("Unchanged", "Inchangé"),"-4","-3","-2","-1","0","1","2","3","4","5"},
                    []() -> std::any  { return GetMutedExposure(); }, [](const std::any &value)
                    { SetMutedExposure(std::any_cast<int>(value)); },
                    []() { SetMutedExposure(SETTINGS_DEFAULT_MUTE_NO_CHANGE);}}
                );
            }

            muteItems.insert(muteItems.end(), {
                new MenuItem{ListItemType::Generic, "Turbo fire A", TR("Enable turbo fire A", "Activer le tir rapide A"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboA(); },
                [](const std::any &value) { SetMuteTurboA(std::any_cast<int>(value));},
                []() { SetMuteTurboA(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire B", TR("Enable turbo fire B", "Activer le tir rapide B"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboB(); },
                [](const std::any &value) { SetMuteTurboB(std::any_cast<int>(value));},
                []() { SetMuteTurboB(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire X", TR("Enable turbo fire X", "Activer le tir rapide X"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboX(); },
                [](const std::any &value) { SetMuteTurboX(std::any_cast<int>(value));},
                []() { SetMuteTurboX(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire Y", TR("Enable turbo fire Y", "Activer le tir rapide Y"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboY(); },
                [](const std::any &value) { SetMuteTurboY(std::any_cast<int>(value));},
                []() { SetMuteTurboY(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire L1", TR("Enable turbo fire L1", "Activer le tir rapide L1"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboL1(); },
                [](const std::any &value) { SetMuteTurboL1(std::any_cast<int>(value));},
                []() { SetMuteTurboL1(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire L2", TR("Enable turbo fire L2", "Activer le tir rapide L2"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboL2(); },
                [](const std::any &value) { SetMuteTurboL2(std::any_cast<int>(value));},
                []() { SetMuteTurboL2(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire R1", TR("Enable turbo fire R1", "Activer le tir rapide R1"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboR1(); },
                [](const std::any &value) { SetMuteTurboR1(std::any_cast<int>(value));},
                []() { SetMuteTurboR1(0);}},
                new MenuItem{ListItemType::Generic, "Turbo fire R2", TR("Enable turbo fire R2", "Activer le tir rapide R2"), {0, 1}, on_off, []() -> std::any
                { return GetMuteTurboR2(); },
                [](const std::any &value) { SetMuteTurboR2(std::any_cast<int>(value));},
                []() { SetMuteTurboR2(0);}}
            });
        }

        if(deviceInfo.hasMuteToggle() && !deviceInfo.hasAnalogSticks()){
            muteItems.push_back(
                new MenuItem{ListItemType::Generic, TR("Dpad mode when toggled", "Mode de la croix en mode FN"), TR("Dpad: default. Joystick: Dpad exclusively acts as analog stick.\nBoth: Dpad and Joystick inputs at the same time.", "Croix : normal. Joystick : la croix émule le stick.\nLes deux : les deux entrées simultanément."), {0, 1, 2}, {"Dpad", "Joystick", TR("Both", "Les deux")}, []() -> std::any
                {
                    if(!GetMuteDisablesDpad() && !GetMuteEmulatesJoystick()) return 0;
                    if(GetMuteDisablesDpad() && GetMuteEmulatesJoystick()) return 1;
                    return 2;
                },
                [](const std::any &value)
                {
                    int v = std::any_cast<int>(value);
                    SetMuteDisablesDpad((v == 1));
                    SetMuteEmulatesJoystick((v > 0));
                },
                []()
                {
                    SetMuteDisablesDpad(0);
                    SetMuteEmulatesJoystick(0);
                }});
        }
        muteItems.push_back(new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu});

        auto notificationsMenu = new MenuList(MenuItemType::Fixed, TR("Notifications", "Notifications"),
        {
            new MenuItem{ListItemType::Generic, TR("Save states", "Sauvegarder les états"), TR("Show notification when saving game state", "Notifier lors de la sauvegarde d’un état"), {false, true}, on_off,
            []() -> std::any { return CFG_getNotifyManualSave(); },
            [](const std::any &value) { CFG_setNotifyManualSave(std::any_cast<bool>(value)); },
            []() { CFG_setNotifyManualSave(CFG_DEFAULT_NOTIFY_MANUAL_SAVE);}},
            new MenuItem{ListItemType::Generic, TR("Load states", "Charger les états"), TR("Show notification when loading game state", "Notifier lors du chargement d’un état"), {false, true}, on_off,
            []() -> std::any { return CFG_getNotifyLoad(); },
            [](const std::any &value) { CFG_setNotifyLoad(std::any_cast<bool>(value)); },
            []() { CFG_setNotifyLoad(CFG_DEFAULT_NOTIFY_LOAD);}},
            new MenuItem{ListItemType::Generic, TR("Screenshots", "Captures d’écran"), TR("Show notification when taking a screenshot", "Notifier lors d’une capture d’écran"), {false, true}, on_off,
            []() -> std::any { return CFG_getNotifyScreenshot(); },
            [](const std::any &value) { CFG_setNotifyScreenshot(std::any_cast<bool>(value)); },
            []() { CFG_setNotifyScreenshot(CFG_DEFAULT_NOTIFY_SCREENSHOT);}},
            new MenuItem{ListItemType::Generic, TR("Vol / Display Adjustments", "Réglages volume / affichage"), TR("Show overlay for volume, brightness,\nand color temp adjustments", "Afficher les réglages du volume, de la luminosité\net de la température des couleurs"), {false, true}, on_off,
            []() -> std::any { return CFG_getNotifyAdjustments(); },
            [](const std::any &value) { CFG_setNotifyAdjustments(std::any_cast<bool>(value)); },
            []() { CFG_setNotifyAdjustments(CFG_DEFAULT_NOTIFY_ADJUSTMENTS);}},
            new MenuItem{ListItemType::Generic, TR("Duration", "Durée"), TR("How long notifications stay on screen", "Durée d’affichage des notifications"), notify_duration_values, notify_duration_labels,
            []() -> std::any { return CFG_getNotifyDuration(); },
            [](const std::any &value) { CFG_setNotifyDuration(std::any_cast<int>(value)); },
            []() { CFG_setNotifyDuration(CFG_DEFAULT_NOTIFY_DURATION);}},
            new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu},
        });

        // RetroAchievements keyboard prompts
        auto raUsernamePrompt = new KeyboardPrompt(TR("Enter Username", "Saisir le nom d’utilisateur"), [](AbstractMenuItem &item) -> InputReactionHint {
            CFG_setRAUsername(item.getName().c_str());
            return Exit;
        });

        auto raPasswordPrompt = new KeyboardPrompt(TR("Enter Password", "Saisir le mot de passe"), [](AbstractMenuItem &item) -> InputReactionHint {
            CFG_setRAPassword(item.getName().c_str());
            return Exit;
        });

        auto retroAchievementsMenu = new MenuList(MenuItemType::Fixed, "RetroAchievements",
        {
            new MenuItem{ListItemType::Generic, TR("Enable Achievements", "Activer les succès"), TR("Enable RetroAchievements integration", "Activer l’intégration RetroAchievements"), {false, true}, on_off,
            []() -> std::any { return CFG_getRAEnable(); },
            [](const std::any &value) { CFG_setRAEnable(std::any_cast<bool>(value)); },
            []() { CFG_setRAEnable(CFG_DEFAULT_RA_ENABLE);}},
            new TextInputMenuItem{TR("Username", "Nom d’utilisateur"), TR("RetroAchievements username", "Nom d’utilisateur RetroAchievements"),
            []() -> std::any {
                std::string username = CFG_getRAUsername();
                return username.empty() ? std::string(TR("(not set)", "(non défini)")) : username;
            },
            [raUsernamePrompt](AbstractMenuItem &item) -> InputReactionHint {
                raUsernamePrompt->setInitialText(CFG_getRAUsername());
                item.defer(true);
                return NoOp;
            }, raUsernamePrompt},
            new TextInputMenuItem{TR("Password", "Mot de passe"), TR("RetroAchievements password", "Mot de passe RetroAchievements"),
            []() -> std::any {
                std::string password = CFG_getRAPassword();
                return password.empty() ? std::string(TR("(not set)", "(non défini)")) : std::string("********");
            },
            [raPasswordPrompt](AbstractMenuItem &item) -> InputReactionHint {
                raPasswordPrompt->setInitialText(CFG_getRAPassword());
                item.defer(true);
                return NoOp;
            }, raPasswordPrompt},
            new MenuItem{ListItemType::Button, TR("Authenticate", "Authentifier"), TR("Test credentials and retrieve API token", "Tester les identifiants et obtenir un jeton API"),
            [](AbstractMenuItem &item) -> InputReactionHint {
                const char* username = CFG_getRAUsername();
                const char* password = CFG_getRAPassword();

                if (!username || strlen(username) == 0 || !password || strlen(password) == 0) {
                    item.setDesc(TR("Error: Username and password required", "Erreur : nom d’utilisateur et mot de passe requis"));
                    return NoOp;
                }

                item.setDesc(TR("Authenticating...", "Authentification..."));

                RA_AuthResponse response;
                RA_AuthResult result = RA_authenticateSync(username, password, &response);

                if (result == RA_AUTH_SUCCESS) {
                    CFG_setRAToken(response.token);
                    CFG_setRAAuthenticated(true);
                    std::string desc = TR("Authenticated as ", "Authentifié : ") + std::string(response.display_name);
                    item.setDesc(desc);
                } else {
                    CFG_setRAToken("");
                    CFG_setRAAuthenticated(false);
                    std::string desc = TR("Error: ", "Erreur : ") + std::string(response.error_message);
                    item.setDesc(desc);
                }
                return NoOp;
            }},
            new StaticMenuItem{ListItemType::Generic, TR("Status", "État"), TR("Authentication status", "État de l’authentification"),
            []() -> std::any {
                if (CFG_getRAAuthenticated() && strlen(CFG_getRAToken()) > 0) {
                    return std::string(TR("Authenticated", "Authentifié"));
                }
                return std::string(TR("Not authenticated", "Non authentifié"));
            }},
            // TODO: Hardcore mode hidden until feature is fully implemented and ready for the emulator approval process done by the RetroAchievements team
            // new MenuItem{ListItemType::Generic, TR("Hardcore Mode", "Mode Hardcore"), TR("Disable save states and cheats for achievements", "Désactiver états et triches pour les succès"), {false, true}, on_off,
            // []() -> std::any { return CFG_getRAHardcoreMode(); },
            // [](const std::any &value) { CFG_setRAHardcoreMode(std::any_cast<bool>(value)); },
            // []() { CFG_setRAHardcoreMode(CFG_DEFAULT_RA_HARDCOREMODE);}},
            new MenuItem{ListItemType::Generic, TR("Show Notifications", "Afficher les notifications"), TR("Show achievement unlock notifications", "Afficher les notifications de succès débloqués"), {false, true}, on_off,
            []() -> std::any { return CFG_getRAShowNotifications(); },
            [](const std::any &value) { CFG_setRAShowNotifications(std::any_cast<bool>(value)); },
            []() { CFG_setRAShowNotifications(CFG_DEFAULT_RA_SHOW_NOTIFICATIONS);}},
            new MenuItem{ListItemType::Generic, TR("Show Challenge Indicators", "Afficher les défis"), TR("Show a trophy indicator while a challenge achievement is active", "Afficher un trophée pendant un défi actif"), {false, true}, on_off,
            []() -> std::any { return CFG_getRAShowChallengeIndicators(); },
            [](const std::any &value) { CFG_setRAShowChallengeIndicators(std::any_cast<bool>(value)); },
            []() { CFG_setRAShowChallengeIndicators(CFG_DEFAULT_RA_SHOW_CHALLENGE_INDICATORS);}},
            new MenuItem{ListItemType::Generic, TR("Notification Duration", "Durée des notifications"), TR("How long achievement notifications stay on screen", "Durée d’affichage des notifications de succès"), notify_duration_values, notify_duration_labels,
            []() -> std::any { return CFG_getRANotificationDuration(); },
            [](const std::any &value) { CFG_setRANotificationDuration(std::any_cast<int>(value)); },
            []() { CFG_setRANotificationDuration(CFG_DEFAULT_RA_NOTIFICATION_DURATION);}},
            new MenuItem{ListItemType::Generic, TR("Progress Duration", "Durée de progression"), TR("Duration for progress updates (top-left). Off to disable.", "Durée des notifications de progression (en haut à gauche)."), progress_duration_values, progress_duration_labels,
            []() -> std::any { return CFG_getRAProgressNotificationDuration(); },
            [](const std::any &value) { CFG_setRAProgressNotificationDuration(std::any_cast<int>(value)); },
            []() { CFG_setRAProgressNotificationDuration(CFG_DEFAULT_RA_PROGRESS_NOTIFICATION_DURATION);}},
            new MenuItem{ListItemType::Generic, TR("Achievement Sort Order", "Tri des succès"), TR("How achievements are sorted in the in-game menu", "Ordre des succès dans le menu en jeu"), ra_sort_values, ra_sort_labels,
            []() -> std::any { return CFG_getRAAchievementSortOrder(); },
            [](const std::any &value) { CFG_setRAAchievementSortOrder(std::any_cast<int>(value)); },
            []() { CFG_setRAAchievementSortOrder(CFG_DEFAULT_RA_ACHIEVEMENT_SORT_ORDER);}},
            new MenuItem{ListItemType::Button, TR("Sync Offline Unlocks", "Synchroniser les succès hors ligne"),
            []() -> std::string {
                uint32_t count = 0;
                RA_Sync_hasPendingUnlocks(&count);
                if (count > 0) {
                    char buf[64];
                    snprintf(buf, sizeof(buf), "%u pending \u2014 send to RA server", count);
                    return std::string(buf);
                }
                return std::string(TR("No pending unlocks", "Aucun succès en attente"));
            }(),
            [](AbstractMenuItem &item) -> InputReactionHint {
                // Check authentication
                if (!CFG_getRAAuthenticated() || strlen(CFG_getRAToken()) == 0) {
                    item.setDesc(TR("Not authenticated", "Non authentifié"));
                    return NoOp;
                }

                // Check for pending unlocks
                uint32_t pending = 0;
                if (!RA_Sync_hasPendingUnlocks(&pending) || pending == 0) {
                    item.setDesc(TR("No pending unlocks", "Aucun succès en attente"));
                    return NoOp;
                }

                // Show initial overlay with cancel hint
                char msg[128];
                snprintf(msg, sizeof(msg), TR("Syncing %u achievement%s...\n\n(0/%u)", "Synchronisation de %u succès%s...\n\n(0/%u)"),
                         pending, pending == 1 ? "" : "s", pending);
                MenuList::showOverlay(msg, OverlayDismissMode::None);

                // Shared state between sync thread and main thread
                SDL_atomic_t cancel;
                SDL_AtomicSet(&cancel, 0);
                std::atomic<bool> done{false};
                std::mutex progress_mutex;
                std::string progress_msg;
                std::atomic<bool> progress_dirty{false};
                RA_SyncResult sync_result = {0, 0, 0, 0};

                // Progress callback updates shared message string
                struct ProgressCtx {
                    std::mutex* mutex;
                    std::atomic<bool>* dirty;
                    std::string* msg;
                    uint32_t total;
                };
                ProgressCtx pctx = {&progress_mutex, &progress_dirty, &progress_msg, pending};

                // Launch sync on background thread (game_id=0 for all games, NULL config for interactive defaults)
                std::thread sync_thread([&]() {
                    sync_result = RA_Sync_syncAll(0, NULL, &cancel,
                        [](uint32_t current, uint32_t total, bool success, void* userdata) {
                            auto* ctx = static_cast<ProgressCtx*>(userdata);
                            char buf[128];
                            snprintf(buf, sizeof(buf), TR("Syncing achievements...\n\n(%u/%u)", "Synchronisation des succès...\n\n(%u/%u)"),
                                     current, ctx->total);
                            {
                                std::lock_guard<std::mutex> lock(*ctx->mutex);
                                *ctx->msg = buf;
                            }
                            ctx->dirty->store(true);
                        }, &pctx);
                    done.store(true);
                });

                // Main thread: poll for B-button cancel and update overlay
                while (!done.load()) {
                    GFX_startFrame();
                    PAD_poll();

                    if (PAD_justPressed(BTN_B)) {
                        SDL_AtomicSet(&cancel, 1);
                        MenuList::showOverlay(TR("Cancelling sync...", "Annulation de la synchronisation..."), OverlayDismissMode::None);
                    }

                    // Update overlay if progress changed
                    if (progress_dirty.exchange(false)) {
                        std::string current_msg;
                        {
                            std::lock_guard<std::mutex> lock(progress_mutex);
                            current_msg = progress_msg;
                        }
                        if (!SDL_AtomicGet(&cancel)) {
                            MenuList::showOverlay(current_msg, OverlayDismissMode::None);
                        }
                    }

                    GFX_sync();
                }

                sync_thread.join();
                MenuList::hideOverlay();

                // Update button description with result
                if (SDL_AtomicGet(&cancel) && sync_result.synced == 0) {
                    item.setDesc(TR("Sync cancelled", "Synchronisation annulée"));
                } else if (SDL_AtomicGet(&cancel) && sync_result.synced > 0) {
                    snprintf(msg, sizeof(msg), TR("Cancelled: %u of %u synced", "Annulé : %u sur %u synchronisés"),
                             sync_result.synced, sync_result.total);
                    item.setDesc(msg);
                } else if (sync_result.failed > 0) {
                    snprintf(msg, sizeof(msg), TR("Incomplete: %u synced, retry later", "Incomplet : %u synchronisés, réessayez plus tard"),
                             sync_result.synced);
                    item.setDesc(msg);
                } else if (sync_result.synced > 0) {
                    snprintf(msg, sizeof(msg), TR("Synced %u achievement%s", "%u succès synchronisé%s"),
                             sync_result.synced, sync_result.synced == 1 ? "" : "s");
                    item.setDesc(msg);
                } else {
                    item.setDesc(TR("No pending unlocks", "Aucun succès en attente"));
                }

                return NoOp;
            }},
            new MenuItem{ListItemType::Button, TR("Reset to defaults", "Rétablir les valeurs par défaut"), TR("Resets all options in this menu to their default values.", "Rétablir les valeurs par défaut de ce menu."), ResetCurrentMenu},
        });

        auto minarchMenu = new MenuList(MenuItemType::Fixed, TR("In-Game", "En jeu"),
        {
            new MenuItem{ListItemType::Generic, TR("Quick resume on power off", "Reprise rapide après arrêt"),
                TR("Resume the active game after a controlled shutdown.", "Reprendre le jeu après un arrêt normal."), {false, true}, on_off,
                []() -> std::any { return CFG_getQuickResume(); },
                [](const std::any &v) { CFG_setQuickResume(std::any_cast<bool>(v)); },
                []() { CFG_setQuickResume(CFG_DEFAULT_QUICK_RESUME); }},
            new MenuItem{ListItemType::Generic, TR("Auto save and load", "Sauvegarde et chargement auto"),
                TR("Save on exit and load the newest state on normal launch.", "Sauvegarder en quittant et charger l’état le plus récent."), {false, true}, on_off,
                []() -> std::any { return CFG_getAutoState(); },
                [](const std::any &v) { CFG_setAutoState(std::any_cast<bool>(v)); },
                []() { CFG_setAutoState(CFG_DEFAULT_AUTO_STATE); }},
            new MenuItem{ListItemType::Generic, TR("Notifications", "Notifications"), TR("Save state notifications", "Notifications des états de sauvegarde"), {}, {}, nullptr, nullptr, DeferToSubmenu, notificationsMenu},
            new MenuItem{ListItemType::Generic, "RetroAchievements", TR("Achievement tracking settings", "Paramètres de suivi des succès"), {}, {}, nullptr, nullptr, DeferToSubmenu, retroAchievementsMenu},
        });

        // We need to alert the user about potential issues if the
        // stock OS was modified in way that are known to cause issues
        std::string bbver = extractBusyBoxVersion(execCommand("cat --help"));
        if (bbver.empty())
            bbver = TR("BusyBox version not found.", "Version de BusyBox introuvable.");
        else if(deviceInfo.getPlatform() == DeviceInfo::tg5040 && bbver.find(BUSYBOX_STOCK_VERSION) == std::string::npos)
            ctx.menu->showOverlay(
                TR("Stock OS changes detected.\n"
                   "This may cause instability or issues.\n"
                   "If you experience problems, please consider\n"
                   "reverting to clean stock firmware.",
                   "Modifications du système d’origine détectées.\n"
                   "Elles peuvent provoquer des dysfonctionnements.\n"
                   "En cas de problème, rétablissez le système d’origine."),
                OverlayDismissMode::DismissOnA);

        auto aboutMenu = new MenuList(MenuItemType::Fixed, TR("About", "À propos"),
        {
            new StaticMenuItem{ListItemType::Generic, TR("NextUI version", "Version de NextUI"), "",
            []() -> std::any {
                std::ifstream t(ROOT_SYSTEM_PATH "/version.txt");
                std::stringstream buffer;
                buffer << t.rdbuf();
                return buffer.str();
            }},
            new StaticMenuItem{ListItemType::Generic, TR("Platform", "Plateforme"), "",
            []() -> std::any {
                return std::string(PLAT_getModel()); }
            },
            new StaticMenuItem{ListItemType::Generic, TR("Stock OS version", "Version du système d’origine"), "",
            []() -> std::any {
                char osver[128];
                PLAT_getOsVersionInfo(osver, 128);
                return std::string(osver); }
            },
            new StaticMenuItem{ListItemType::Generic, TR("Busybox version", "Version de BusyBox"), "",
            [&]() -> std::any { return bbver; }
            },
        });

        MenuList *buttonMenu = buildFnButtonMenu(); // nullptr if this device has none

        std::vector<AbstractMenuItem*> mainItems = {
            new MenuItem{ListItemType::Generic, TR("Appearance", "Apparence"), TR("UI customization", "Personnalisation de l’interface"), {}, {}, nullptr, nullptr, DeferToSubmenu, appearanceMenu},
            new MenuItem{ListItemType::Generic, TR("Display", "Affichage"), "", {}, {}, nullptr, nullptr, DeferToSubmenu, displayMenu},
            new MenuItem{ListItemType::Generic, TR("System", "Système"), "", {}, {}, nullptr, nullptr, DeferToSubmenu, systemMenu},
        };

        if(deviceInfo.hasMuteToggle())
            mainItems.push_back(new MenuItem{ListItemType::Generic, TR("FN switch", "Interrupteur FN"), TR("FN switch settings", "Paramètres de l’interrupteur FN"), {}, {}, nullptr, nullptr, DeferToSubmenu,
                new MenuList(MenuItemType::Fixed, TR("FN Switch", "Interrupteur FN"), muteItems)});

        if(buttonMenu)
            mainItems.push_back(new MenuItem{ListItemType::Generic, TR("Assignments", "Affectations"), TR("Customize button assignments", "Personnaliser les affectations des boutons"), {}, {}, nullptr, nullptr, DeferToSubmenu, buttonMenu});

        mainItems.push_back(new MenuItem{ListItemType::Generic, TR("In-Game", "En jeu"), TR("In-game settings for MinArch", "Paramètres de MinArch en jeu"), {}, {}, nullptr, nullptr, DeferToSubmenu, minarchMenu});

        if(deviceInfo.hasWifi())
            mainItems.push_back(new MenuItem{ListItemType::Generic, TR("Network", "Réseau"), "", {}, {}, nullptr, nullptr, DeferToSubmenu, new Wifi::Menu(appQuit, ctx.dirty)});

        if(deviceInfo.hasBluetooth())
            mainItems.push_back(new MenuItem{ListItemType::Generic, "Bluetooth", "", {}, {}, nullptr, nullptr, DeferToSubmenu, new Bluetooth::Menu(appQuit, ctx.dirty)});

        mainItems.push_back(new MenuItem{ListItemType::Generic, TR("About", "À propos"), "", {}, {}, nullptr, nullptr, DeferToSubmenu, aboutMenu});

        ctx.menu = new MenuList(MenuItemType::List, TR("Main", "Menu principal"), mainItems);

        SDL_Surface* bgbmp = IMG_Load(SDCARD_PATH "/bg.png");
        SDL_Surface* convertedbg = SDL_ConvertSurfaceFormat(bgbmp, SDL_PIXELFORMAT_RGB565, 0);
        if (convertedbg) {
            SDL_FreeSurface(bgbmp);
            SDL_Surface* scaled = SDL_CreateRGBSurfaceWithFormat(0, ctx.screen->w, ctx.screen->h, 32, SDL_PIXELFORMAT_RGB565);
            GFX_blitScaleToFill(convertedbg, scaled);
            bgbmp = scaled;
        }

        // main content (list)
        // PADDING all around
        SDL_Rect listRect = {SCALE1(PADDING), SCALE1(PADDING), ctx.screen->w - SCALE1(PADDING * 2), ctx.screen->h - SCALE1(PADDING * 2)};
        SDL_Rect titleRect = {0, 0, 0, 0};
        // PILL_SIZE above (if showing title)
        if (ctx.appManagesTitle || ctx.appManagesIndicator)
            listRect = dy(listRect, SCALE1(PILL_SIZE));
        // BUTTON_SIZE below (if showing hints)
        if (ctx.appManagesHints)
            listRect.h -= SCALE1(BUTTON_SIZE);
        ctx.menu->performLayout(listRect);

        while (!appQuit)
        {
            GFX_startFrame();
            PAD_poll();

            ctx.menu->handleInput(ctx.dirty, appQuit);

            PWR_update(&ctx.dirty, &ctx.show_setting, nullptr, nullptr);

            int is_online = PWR_isOnline();
            if (was_online!=is_online)
                ctx.dirty = 1;
            was_online = is_online;

            int has_bt = PLAT_btIsConnected();
            if (had_bt != has_bt)
                ctx.dirty = 1;
            had_bt = has_bt;

            if (ctx.dirty)
            {
                GFX_clear(ctx.screen);
                if(bgbmp) {
                    SDL_Rect image_rect = {0, 0, ctx.screen->w, ctx.screen->h};
                    SDL_BlitSurface(bgbmp, NULL, ctx.screen, &image_rect);
                } else {
                    uint32_t bgc = CFG_getColor(COLOR_BACKGROUND);
                    SDL_FillRect(ctx.screen, NULL, SDL_MapRGBA(ctx.screen->format, (bgc >> 24) & 0xFF, (bgc >> 16) & 0xFF, (bgc >> 8) & 0xFF, bgc & 0xFF));
                }

                int ow = 0;

                // indicator area top right
                if (ctx.appManagesIndicator)
                {
                    ow = GFX_blitHardwareGroup(ctx.screen, ctx.show_setting);
                }
                int max_width = ctx.screen->w - SCALE1(PADDING * 2) - ow;

                // title pill
                if (ctx.appManagesTitle)
                {
                    char display_name[256];
                    int text_width = GFX_truncateText(font.large, "Some title", display_name, max_width, SCALE1(BUTTON_PADDING * 2));
                    max_width = MIN(max_width, text_width);

                    SDL_Surface *text;
                    text = TTF_RenderUTF8_Blended(font.large, display_name, COLOR_WHITE);
                    SDL_Rect target = {SCALE1(PADDING), SCALE1(PADDING), max_width, SCALE1(PILL_SIZE)};
                    GFX_blitPillLight(ASSET_WHITE_PILL, ctx.screen, &target);
                    SDL_BlitSurfaceCPP(text, {0, 0, max_width - SCALE1(BUTTON_PADDING * 2), text->h}, ctx.screen, {SCALE1(PADDING + BUTTON_PADDING), SCALE1(PADDING + 4)});
                    SDL_FreeSurface(text);
                }
                else {
                    // just set the titleRect and we will pass it on to the list to populate as needed
                    titleRect = {SCALE1(PADDING), SCALE1(PADDING), max_width, SCALE1(PILL_SIZE)};
                }

                // bottom area, button hints
                if (ctx.appManagesHints)
                {
                    if (ctx.show_setting && !GetHDMI())
                        GFX_blitHardwareHints(ctx.screen, ctx.show_setting);
                    else
                    {
                        char *hints[] = {(char *)("MENU"), (char *)("SLEEP"), NULL};
                        GFX_blitButtonGroup(hints, 0, ctx.screen, 0);
                    }
                    char *hints[] = {(char *)("B"), (char *)("BACK"), (char *)("A"), (char *)("OKAY"), NULL};
                    GFX_blitButtonGroup(hints, 1, ctx.screen, 1);
                }

                ctx.menu->draw(ctx.screen, listRect, titleRect);

                // present
                GFX_flip(ctx.screen);
                ctx.dirty = false;
            }
            else
                GFX_sync();

            // exit so the relauncher can re-init video at the new output
            // resolution (no-op on platforms whose GetHDMI() is stubbed)
            if (GFX_hdmiChanged())
                appQuit = true;
        }

        delete ctx.menu;
        delete appearanceMenu;
        delete systemMenu;
        ctx.menu = NULL;

        // Color pickers are owned by unique_ptrs above; destroyed automatically here.

        QuitSettings();
        PWR_quit();
        PAD_quit();
        BT_quit();
        GFX_quit();

        return EXIT_SUCCESS;
    }
    catch (const std::exception &e)
    {
        LOG_error("%s", e.what());
        QuitSettings();
        PWR_quit();
        PAD_quit();
        BT_quit();
        GFX_quit();

        return EXIT_FAILURE;
    }
}
