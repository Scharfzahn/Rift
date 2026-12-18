#pragma once
#include "../globals.h"
struct ColorEntry { const char *name; uint16_t priColor; uint16_t secColor; uint16_t bgColor; };
static constexpr ColorEntry UI_COLORS[] = {
    {"Default", 0x471F, 0x9A7F, 0x0}, {"White", 0xFFFF, 0xCE79, 0x0}, {"Red", 0xF800, 0xC8E4, 0x0},
    {"Green", 0x07E0, 0x75E4, 0x0}, {"Blue", 0x001F, 0x0019, 0x0}, {"Purple", 0x7819, 0x93B9, 0x0},
    {"Orange", 0xFC40, 0xFE30, 0x0}, {"Yellow", 0xFFE0, 0xCE6A, 0x0},
};
static constexpr int UI_COLOR_COUNT = sizeof(UI_COLORS) / sizeof(UI_COLORS[0]);
