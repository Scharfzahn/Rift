#include "rift_settings.h"
#include "core/display.h"
#include "core/settings.h"      // setUIColor() - Bruce's full RGB-channel picker, kept as "Advanced"
#include "core/settingsColor.h" // UI_COLORS: named colour palette (already used by "UI Color")
#include "core/utils.h"         // addOptionToMainMenu()
#include <globals.h>

namespace {

// Builds the palette list for the primary or secondary colour and lets the user pick one. Applies
// and saves immediately (same pattern as Bruce's other discrete settings, e.g. Menu Layout).
void colorPalette(bool primary) {
    int selected = 0;
    for (int i = 0; i < UI_COLOR_COUNT; i++) {
        uint16_t v = primary ? UI_COLORS[i].priColor : UI_COLORS[i].secColor;
        if ((primary ? bruceConfig.priColor : bruceConfig.secColor) == v) {
            selected = i;
            break;
        }
    }

    while (true) {
        options.clear();
        for (int i = 0; i < UI_COLOR_COUNT; i++) {
            uint16_t v = primary ? UI_COLORS[i].priColor : UI_COLORS[i].secColor;
            bool isCurrent = (primary ? bruceConfig.priColor : bruceConfig.secColor) == v;
            options.push_back(Option(
                UI_COLORS[i].name,
                [v, primary]() {
                    if (primary) bruceConfig.setPriColor(v);
                    else bruceConfig.setSecColor(v);
                },
                isCurrent,   // selected -> riftDrawSubmenu shows a check mark
                nullptr, nullptr, false,
                true,        // enabled
                true, v      // hasColor, color: the swatch is drawn in its own colour
            ));
        }
        const int n = UI_COLOR_COUNT;
        options.push_back({"Back", []() {}});
        selected = loopOptions(
            options, MENU_TYPE_SUBMENU, primary ? "Primary Color" : "Secondary Color", selected
        );
        if (selected < 0 || selected >= n) return; // Back, Esc, or Main Menu
    }
}

} // namespace

void riftColorsMenu() {
    int selected = 0;
    while (true) {
        options = {
            {"Primary",        []() { colorPalette(true); }  },
            {"Secondary",      []() { colorPalette(false); } },
            {"Advanced (RGB)", []() { setUIColor(); }        },
        };
        const int n = (int)options.size();
        addOptionToMainMenu();
        selected = loopOptions(options, MENU_TYPE_SUBMENU, "Colors", selected);
        if (selected < 0 || selected >= n) return;
    }
}

void riftListLayoutMenu() {
    options = {
        {"Vertical (rail)",   []() { bruceConfig.setRiftListLayout(0); }, bruceConfig.riftListLayout == 0},
        {"Horizontal (1/pg)", []() { bruceConfig.setRiftListLayout(1); }, bruceConfig.riftListLayout == 1},
    };
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "List Layout", bruceConfig.riftListLayout);
}

void riftFontMenu() {
    options = {
        {"Rift",    []() { bruceConfig.setRiftFontSet(0); }, bruceConfig.riftFontSet == 0},
        {"Minimal", []() { bruceConfig.setRiftFontSet(1); }, bruceConfig.riftFontSet == 1},
    };
    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "Font", bruceConfig.riftFontSet);
}
