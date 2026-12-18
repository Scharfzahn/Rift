#include "rift_font.h"
#include <globals.h>

#if defined(USE_M5GFX)
#include <M5Unified.h>

// Bruce's TFT wrapper (lib/DisplayDrivers) always targets M5.Display directly: USE_CANVAS (which would
// redirect it to an offscreen M5Canvas instead) is not defined by any board in this firmware. If that
// ever changes, this needs to follow the same M5_DRV macro the wrapper uses.
static const lgfx::IFont *fontFor(RiftFont f) {
    switch (f) {
        case RF_SMALL: return &fonts::DejaVu12;
        case RF_BODY: return &fonts::DejaVu18;
        default: // RF_TITLE: the one size that changes with Setup -> Display & UI -> Font
            return bruceConfig.riftFontSet == 1 ? &fonts::Roboto_Thin_24 : &fonts::Orbitron_Light_24;
    }
}

int riftFontHeight(RiftFont f) {
    auto &d = M5.Display;
    const float sy = d.getTextSizeY();
    d.setTextSize(1);
    int h = d.fontHeight(fontFor(f));
    d.setTextSize(d.getTextSizeX(), sy);
    return h;
}

int riftTextWidth(const String &s, RiftFont f) {
    auto &d = M5.Display;
    const float sx = d.getTextSizeX(), sy = d.getTextSizeY();
    d.setTextSize(1);
    int w = d.textWidth(s.c_str(), fontFor(f));
    d.setTextSize(sx, sy);
    return w;
}

void riftText(const String &s, int x, int y, RiftAlign align, RiftFont f, uint16_t fg, uint16_t bg) {
    auto &d = M5.Display;
    const float sx = d.getTextSizeX(), sy = d.getTextSizeY();
    d.setFont(fontFor(f));
    d.setTextSize(1);
    d.setTextColor(fg, bg);
    const int w = d.textWidth(s.c_str());
    int xx = x;
    if (align == RA_CENTER) xx = x - w / 2;
    else if (align == RA_RIGHT) xx = x - w;
    d.setCursor(xx, y);
    d.print(s.c_str());
    d.setFont(&fonts::Font0); // back to the default font used by the rest of the firmware
    d.setTextSize(sx, sy);
}

#else // other display backends: scaled default font

static int sizeFor(RiftFont f) { return f == RF_SMALL ? FP : (f == RF_BODY ? FM : FG); }

int riftFontHeight(RiftFont f) { return LH * sizeFor(f); }
int riftTextWidth(const String &s, RiftFont f) { return (int)s.length() * LW * sizeFor(f); }

void riftText(const String &s, int x, int y, RiftAlign align, RiftFont f, uint16_t fg, uint16_t bg) {
    tft.setTextSize(sizeFor(f));
    tft.setTextColor(fg, bg);
    int w = riftTextWidth(s, f);
    int xx = align == RA_CENTER ? x - w / 2 : (align == RA_RIGHT ? x - w : x);
    tft.setCursor(xx, y);
    tft.print(s);
}

#endif

String riftFit(const String &s, int maxW, RiftFont f) {
    if (riftTextWidth(s, f) <= maxW) return s;
    String t = s;
    while (t.length() > 1 && riftTextWidth(t + ".", f) > maxW) t.remove(t.length() - 1);
    return t + ".";
}
