// Rift - own line icons for the main menu. One consistent style: 2 px strokes in the primary colour,
// small accents in the secondary colour, all drawn from basic shapes (no bitmaps).
#include "rift_theme.h"
#include <globals.h>
#include <math.h>

bool riftDrawMenuIcon(const String &name, int cx, int cy, int r, uint16_t pri, uint16_t sec, uint16_t bg) {
    const float sc = r / 24.0f;
    const float lw = sc * 2.3f < 2.0f ? 2.0f : sc * 2.3f; // stroke width
    const int th = (int)lroundf(lw);

    auto P = [&](float v) { return (int)lroundf(v * sc); };
    auto line = [&](float x0, float y0, float x1, float y1, uint16_t c) {
        tft.drawWideLine(cx + P(x0), cy + P(y0), cx + P(x1), cy + P(y1), lw, c, bg);
    };
    auto arc = [&](float x, float y, float rad, int a0, int a1, uint16_t c) {
        int R = P(rad);
        tft.drawArc(cx + P(x), cy + P(y), R, R - th + 1 > 0 ? R - th + 1 : 0, a0, a1, c, bg);
    };
    auto ring = [&](float x, float y, float rad, uint16_t c) { arc(x, y, rad, 0, 360, c); };
    auto dot = [&](float x, float y, float rad, uint16_t c) {
        int R = P(rad);
        tft.fillCircle(cx + P(x), cy + P(y), R < 1 ? 1 : R, c);
    };
    auto rrect = [&](float x, float y, float w, float h, float rad, uint16_t c) {
        int X = cx + P(x), Y = cy + P(y), W = P(w), H = P(h), R = P(rad);
        tft.drawRoundRect(X, Y, W, H, R, c);
        tft.drawRoundRect(X + 1, Y + 1, W - 2, H - 2, R > 0 ? R - 1 : 0, c);
    };

    // Rift's own menu names share the icons of the modules behind them.
    String n = name;
    if (n == "Remote") n = "IR";
    else if (n == "Scripts") n = "JS Interpreter";
    else if (n == "Tools") n = "Others";
    else if (n == "Setup") n = "Config";
    else if (n == "Wire Tools") n = "Others";

    if (n == "WiFi") {
        arc(0, 10, 22, 140, 220, pri);
        arc(0, 10, 15, 140, 220, pri);
        arc(0, 10, 8, 140, 220, pri);
        dot(0, 11, 2.6f, sec);
    } else if (n == "BLE") {
        line(-9, -9, 9, 9, pri);
        line(9, 9, 0, 18, pri);
        line(0, 18, 0, -18, pri);
        line(0, -18, 9, -9, pri);
        line(9, -9, -9, 9, pri);
        dot(-17, 0, 1.8f, sec);
        dot(17, 0, 1.8f, sec);
    } else if (n == "RF") {
        line(0, -6, 0, 19, pri);
        dot(0, -8, 3, sec);
        arc(0, -8, 10, 240, 300, pri);
        arc(0, -8, 18, 240, 300, pri);
        arc(0, -8, 10, 60, 120, pri);
        arc(0, -8, 18, 60, 120, pri);
    } else if (n == "NRF24") {
        rrect(-11, -11, 22, 22, 3, pri);
        line(-18, -5, -11, -5, pri);
        line(-18, 5, -11, 5, pri);
        line(11, -5, 18, -5, pri);
        line(11, 5, 18, 5, pri);
        line(-5, -18, -5, -11, pri);
        line(5, -18, 5, -11, pri);
        line(-5, 11, -5, 18, pri);
        line(5, 11, 5, 18, pri);
        dot(0, 0, 3.2f, sec);
    } else if (n == "LoRa") {
        dot(-14, 14, 3.2f, sec);
        arc(-14, 14, 12, 180, 270, pri);
        arc(-14, 14, 21, 180, 270, pri);
        arc(-14, 14, 30, 180, 270, pri);
    } else if (n == "FM") {
        rrect(-20, -5, 40, 24, 4, pri);
        ring(-9, 7, 6, pri);
        dot(-9, 7, 1.8f, sec);
        line(3, 3, 15, 3, sec);
        line(3, 11, 15, 11, sec);
        line(10, -5, 18, -19, sec);
    } else if (n == "IR") {
        rrect(-8, -20, 16, 40, 5, pri);
        dot(0, -12, 3, sec);
        dot(0, -2, 2, pri);
        dot(0, 6, 2, pri);
        dot(0, 13, 2, pri);
        arc(0, -12, 15, 235, 305, sec);
        arc(0, -12, 22, 235, 305, sec);
    } else if (n == "Ethernet") {
        rrect(-13, -9, 26, 20, 3, pri);
        line(-6, -3, -6, 5, sec);
        line(-2, -3, -2, 5, sec);
        line(2, -3, 2, 5, sec);
        line(6, -3, 6, 5, sec);
        line(0, 11, 0, 20, pri);
    } else if (n == "GPS") {
        ring(0, -6, 12, pri);
        line(-9, 3, 0, 20, pri);
        line(9, 3, 0, 20, pri);
        dot(0, -6, 4, sec);
    } else if (n == "RFID") {
        rrect(-18, -11, 36, 22, 4, pri);
        rrect(-12, -5, 9, 9, 2, sec);
        arc(5, 0, 5, 240, 300, pri);
        arc(5, 0, 11, 240, 300, pri);
    } else if (n == "Files") {
        line(-18, -12, -6, -12, pri);
        line(-6, -12, -3, -8, pri);
        rrect(-18, -8, 36, 25, 3, pri);
        line(-11, 1, 11, 1, sec);
    } else if (n == "JS Interpreter") {
        line(-7, -10, -17, 0, pri);
        line(-17, 0, -7, 10, pri);
        line(7, -10, 17, 0, pri);
        line(17, 0, 7, 10, pri);
        line(3, -15, -3, 15, sec);
    } else if (n == "Clock") {
        ring(0, 0, 18, pri);
        line(0, 0, 0, -11, pri);
        line(0, 0, 8, 5, sec);
        dot(0, 0, 2.2f, sec);
    } else if (n == "Others") {
        rrect(-16, -16, 13, 13, 2, pri);
        rrect(3, -16, 13, 13, 2, pri);
        rrect(-16, 3, 13, 13, 2, pri);
        tft.fillRoundRect(cx + P(3), cy + P(3), P(13), P(13), P(2), sec);
    } else if (n == "Wire Tools") {
        ring(-14, -12, 4.5f, pri);
        ring(14, 12, 4.5f, sec);
        line(-14, -7, -14, 0, pri);
        line(-14, 0, 14, 0, pri);
        line(14, 0, 14, 7, pri);
    } else if (n == "Config") {
        ring(0, 0, 9, pri);
        for (int k = 0; k < 8; k++) {
            float a = k * 3.14159265f / 4;
            line(cosf(a) * 13, sinf(a) * 13, cosf(a) * 19, sinf(a) * 19, pri);
        }
        dot(0, 0, 3, sec);
    } else if (n == "Connect") {
        rrect(-19, -7, 24, 14, 7, pri);
        rrect(-5, -7, 24, 14, 7, sec);
    } else if (n == "Keys") {
        rrect(-20, -10, 40, 22, 3, pri);
        for (int i = 0; i < 5; i++) dot(-12 + i * 6, -4, 1.4f, sec);
        for (int i = 0; i < 4; i++) dot(-9 + i * 6, 2, 1.4f, sec);
        line(-9, 8, 9, 8, pri);
    } else if (n == "Modules") {
        rrect(-15, -15, 20, 20, 3, pri);
        rrect(-5, -5, 20, 20, 3, sec);
    } else if (n == "Play") {
        rrect(-20, -9, 40, 21, 8, pri);
        line(-12, 1, -4, 1, pri);
        line(-8, -3, -8, 5, pri);
        dot(8, -2, 2.2f, sec);
        dot(14, 3, 2.2f, sec);
    } else if (n == "Rift") {
        riftDrawPortalGlyph(cx, cy, P(21), pri, sec, bg);
    } else {
        return false;
    }
    return true;
}
