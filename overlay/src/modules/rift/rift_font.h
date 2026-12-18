// Rift - text rendering with its own fonts (DejaVu for reading, Orbitron for headings) instead of the
// built-in 6x8 pixel font. Only the Rift screens use it; the rest of the firmware keeps its font.
#pragma once
#include <Arduino.h>

enum RiftFont { RF_SMALL = 0, RF_BODY = 1, RF_TITLE = 2 };
enum RiftAlign { RA_LEFT = 0, RA_CENTER = 1, RA_RIGHT = 2 };

int riftFontHeight(RiftFont f);
int riftTextWidth(const String &s, RiftFont f);

// y is the top of the line box. There is no "transparent" background in this display API (LovyanGFX
// treats an equal fore/back colour as an opaque fill, not a transparent draw) -- bg must be the real
// colour already behind the text, exactly like Bruce's own tft.setTextColor(fg, bg) calls.
void riftText(const String &s, int x, int y, RiftAlign align, RiftFont f, uint16_t fg, uint16_t bg);

// Shortens `s` with a trailing "." until it fits maxW pixels.
String riftFit(const String &s, int maxW, RiftFont f);
