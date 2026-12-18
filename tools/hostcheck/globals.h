#pragma once
#include "Arduino.h"
struct BruceCfg {
    uint16_t priColor, secColor, bgColor;
    int bright;
    int riftListLayout;
    int riftFontSet;
    void setPriColor(uint16_t v) { priColor = v; }
    void setSecColor(uint16_t v) { secColor = v; }
    void setRiftListLayout(int v) { riftListLayout = v; }
    void setRiftFontSet(int v) { riftFontSet = v; }
};
extern BruceCfg bruceConfig;
extern volatile bool NextPress, PrevPress, UpPress, DownPress, SelPress, EscPress, AnyKeyPress;
inline bool check(volatile bool &b, bool = true) { bool v = b; b = false; return v; }
struct Option {
    String label;
    std::function<void()> operation;
    bool selected = false;
    bool enabled = true;
    bool (*hover)(void *, bool) = nullptr;
    void *hoverPointer = nullptr;
    bool hovered = false;
    bool hasColor = false;
    uint16_t color = 0;
    Option() {}
    Option(
        const String &lbl, const std::function<void()> &op, bool sel = false,
        bool (*hov)(void *, bool) = nullptr, void *ptr = nullptr, bool hvrd = false, bool en = true,
        bool hasClr = false, uint16_t clr = 0
    )
        : label(lbl), operation(op), selected(sel), enabled(en), hover(hov), hoverPointer(ptr), hovered(hvrd),
          hasColor(hasClr), color(clr) {}
};
extern std::vector<Option> options;
inline bool psramFound() { return true; }
inline void *ps_malloc(size_t n) { return malloc(n); }
#include <string>
inline bool setupSdCard() { return true; }
#include "core/sd_functions.h"
extern bool returnToMenu;
