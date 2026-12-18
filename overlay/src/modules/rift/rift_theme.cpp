#include "rift_theme.h"
#include "rift_font.h"
#include "core/display.h"
#include <MenuItemInterface.h>
#include <globals.h>
#include <math.h>

// ---------------------------------------------------------------------------------------------
// Colours (follow the user's choice)
// ---------------------------------------------------------------------------------------------

uint16_t riftBlend(uint16_t a, uint16_t b, int t) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int r = ar + (br - ar) * t / 256, g = ag + (bg - ag) * t / 256, bl = ab + (bb - ab) * t / 256;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

uint16_t riftDim() { return riftBlend(bruceConfig.secColor, bruceConfig.bgColor, 150); }

// ---------------------------------------------------------------------------------------------
// Portal glyph
// ---------------------------------------------------------------------------------------------

// drawArc with wrap-around handling (angles in degrees, `span` may cross 360).
static void arcWrapped(int cx, int cy, int r, int ir, int a0, int span, uint16_t fg, uint16_t bg) {
    a0 %= 360;
    if (a0 < 0) a0 += 360;
    int a1 = a0 + span;
    if (a1 <= 360) {
        tft.drawArc(cx, cy, r, ir, a0, a1, fg, bg);
    } else {
        tft.drawArc(cx, cy, r, ir, a0, 360, fg, bg);
        tft.drawArc(cx, cy, r, ir, 0, a1 - 360, fg, bg);
    }
}

void riftDrawPortalGlyph(int cx, int cy, int r, uint16_t pri, uint16_t sec, uint16_t bg, int rotation, bool simple) {
    if (r < 6) return;
    // outer ring: three arcs with gaps, turned by `rotation` degrees
    for (int i = 0; i < 3; i++) {
        arcWrapped(cx, cy, r, r - max(2, r / 12), rotation + i * 120 + 8, 90, pri, bg);
    }
    // inner ring turning the other way, in the secondary colour
    int r2 = simple ? r * 17 / 20 : r * 3 / 4;
    for (int i = 0; i < 4; i++) {
        arcWrapped(cx, cy, r2, r2 - max(1, r / 16), (360 - rotation) + i * 90 + 10, 58, sec, bg);
    }
    if (simple) return;
    // event horizon + core
    int r3 = r / 2;
    tft.drawArc(cx, cy, r3, r3 - max(1, r / 14), 0, 360, pri, bg);
    tft.fillCircle(cx, cy, max(2, r / 6), sec);
}

// ---------------------------------------------------------------------------------------------
// Frame / status bar pieces
// ---------------------------------------------------------------------------------------------

void riftDrawFrame() {
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int x0 = m, y0 = m, x1 = tftWidth - m - 1, y1 = tftHeight - m - 1;
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor;

    // soft outline
    tft.drawRoundRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1, 5, riftDim());

    // cyan corner brackets (2 px)
    const int L = 14;
    for (int k = 0; k < 2; k++) {
        tft.drawFastHLine(x0 + 3, y0 + k, L, pri);
        tft.drawFastVLine(x0 + k, y0 + 3, L, pri);
        tft.drawFastHLine(x1 - 3 - L + 1, y0 + k, L, pri);
        tft.drawFastVLine(x1 - k, y0 + 3, L, pri);
        tft.drawFastHLine(x0 + 3, y1 - k, L, pri);
        tft.drawFastVLine(x0 + k, y1 - 3 - L + 1, L, pri);
        tft.drawFastHLine(x1 - 3 - L + 1, y1 - k, L, pri);
        tft.drawFastVLine(x1 - k, y1 - 3 - L + 1, L, pri);
    }

    // separator: dotted line, brighter towards the middle
    const int sy = STATUS_BAR_HEIGHT - 5;
    const int cx = tftWidth / 2;
    for (int x = x0 + 4; x < x1 - 3; x += 3) tft.drawPixel(x, sy, abs(x - cx) < 30 ? pri : sec);
}

// ---------------------------------------------------------------------------------------------
// Status bar
// ---------------------------------------------------------------------------------------------

static void drawWifiGlyph(int x, int y, uint16_t col, uint16_t bg) {
    // 16 px wide, arcs open upwards, dot at the bottom
    tft.drawArc(x + 8, y + 13, 13, 11, 140, 220, col, bg);
    tft.drawArc(x + 8, y + 13, 9, 7, 140, 220, col, bg);
    tft.drawArc(x + 8, y + 13, 5, 3, 140, 220, col, bg);
    tft.fillCircle(x + 8, y + 13, 1, col);
}

static void drawBleGlyph(int x, int y, uint16_t col) {
    tft.drawLine(x + 1, y + 3, x + 7, y + 9, col);
    tft.drawLine(x + 7, y + 9, x + 4, y + 13, col);
    tft.drawLine(x + 4, y + 13, x + 4, y + 1, col);
    tft.drawLine(x + 4, y + 1, x + 7, y + 5, col);
    tft.drawLine(x + 7, y + 5, x + 1, y + 11, col);
}

void riftDrawStatusBar(int battery, bool charging, bool wifiOn, bool bleOn) {
    const uint16_t pri = bruceConfig.priColor, bg = bruceConfig.bgColor;
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int sepY = STATUS_BAR_HEIGHT - 5;

    tft.fillRect(m + 3, m + 2, tftWidth - 2 * (m + 3), sepY - (m + 2), bg);

    // middle: RIFT (sits on the separator line)
    const int th = riftFontHeight(RF_BODY);
    riftText("RIFT", tftWidth / 2, sepY - th + 1, RA_CENTER, RF_BODY, pri, bg);

    // left: WiFi symbol while WiFi is on, Bluetooth symbol while connected
    int lx = m + 7;
    if (wifiOn) {
        drawWifiGlyph(lx, m + 3, pri, bg);
        lx += 20;
    }
    if (bleOn) drawBleGlyph(lx, m + 4, pri);

    // right: battery
    if (battery > 0) {
        const int bw = 34, bh = 18;
        const int bx = tftWidth - m - bw - 2, by = m + 1;
        riftDrawBatteryIcon(bx, by, bw, bh, battery, battery < 16 ? RIFT_RED : pri);
        String t = charging ? String("CHG") : String(battery) + "%";
        riftText(t, bx, m + 6, RA_RIGHT, RF_SMALL, charging ? RIFT_MINT : pri, bg);
    }
}

void riftDrawBatteryIcon(int bx, int by, int bw, int bh, int percent, uint16_t color) {
    const uint16_t bg = bruceConfig.bgColor;
    const bool low = percent < 16;
    const uint16_t body = low ? RIFT_RED : riftDim();
    const uint16_t seg = low ? RIFT_RED : color;

    // draw a bit smaller than the box so it keeps clear of the frame
    const int x = bx + 2, y = by + 3, w = bw - 7, h = bh - 6;
    const int capW = max(2, w / 12);

    tft.fillRect(bx, by, bw, bh, bg);
    tft.drawRoundRect(x, y, w - capW, h, 3, body);
    tft.fillRect(x + w - capW, y + h / 3, capW, h - 2 * (h / 3), body); // cap

    const int n = 5, gap = 1;
    const int ix = x + 2, iy = y + 2, iw = w - capW - 4, ih = h - 4;
    const int sw = (iw - (n - 1) * gap) / n;
    int filled = (percent * n + 99) / 100;
    if (filled < 1) filled = 1;
    if (filled > n) filled = n;
    for (int i = 0; i < filled; i++) tft.fillRect(ix + i * (sw + gap), iy, sw, ih, seg);
}

void riftTitleMarks(int xCenter, int textW, int y) {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor;
    int lx = xCenter - textW / 2 - 9;
    int rx = xCenter + textW / 2 + 9;
    tft.drawFastHLine(lx - 8, y, 6, sec);
    tft.drawCircle(lx, y, 2, pri);
    tft.drawCircle(rx, y, 2, pri);
    tft.drawFastHLine(rx + 4, y, 6, sec);
}

// ---------------------------------------------------------------------------------------------
// Message panel
// ---------------------------------------------------------------------------------------------

static uint16_t mapAccent(uint16_t c) {
    switch (c) {
        case TFT_RED: return RIFT_RED;
        case TFT_YELLOW: return RIFT_AMBER;
        case TFT_BLUE: return RIFT_CYAN;
        case TFT_DARKGREEN: return RIFT_MINT;
        default: return c;
    }
}

void riftDrawPanel(int x, int y, int w, int h, uint16_t accent) {
    const uint16_t acc = mapAccent(accent);
    const uint16_t dim = riftBlend(acc, bruceConfig.bgColor, 128);
    tft.fillRoundRect(x, y, w, h, 7, bruceConfig.bgColor);
    tft.drawRoundRect(x, y, w, h, 7, acc);
    tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 6, dim); // inner line
    tft.fillRoundRect(x, y, 6, h, 3, acc);                 // accent bar on the left
    tft.drawFastVLine(x + w - 4, y + h / 2 - 3, 7, acc);   // small notch on the right edge
}

// Splits `text` into lines that fit maxW pixels (breaking at spaces and at '\n').
static int wrapLines(const String &text, int maxW, RiftFont f, String *out, int maxLines) {
    int n = 0;
    String line = "";
    int i = 0;
    const int len = text.length();
    while (i <= len && n < maxLines) {
        int j = i;
        while (j < len && text[j] != ' ' && text[j] != '\n') j++;
        String word = text.substring(i, j);
        bool hardBreak = (j < len && text[j] == '\n');
        String test = line.length() ? line + " " + word : word;
        if (riftTextWidth(test, f) <= maxW || line.length() == 0) {
            line = test;
        } else {
            out[n++] = line;
            line = word;
        }
        if (hardBreak && n < maxLines) {
            out[n++] = line;
            line = "";
        }
        i = j + 1;
    }
    if (line.length() && n < maxLines) out[n++] = line;
    for (int k = 0; k < n; k++) out[k] = riftFit(out[k], maxW, f);
    return n;
}

void riftDialog(const String &text, uint16_t accent) {
    const int px = BORDER_PAD_X;
    const int pw = tftWidth - 2 * px;
    const int maxW = pw - 26;
    RiftFont f = RF_BODY;
    if (riftTextWidth(text, f) > maxW && text.indexOf('\n') < 0) f = RF_SMALL;
    String lines[5];
    int n = wrapLines(text, maxW, f, lines, 5);
    if (n > 3 && f == RF_BODY) {
        f = RF_SMALL;
        n = wrapLines(text, maxW, f, lines, 5);
    }
    const int lineH = riftFontHeight(f) + 2;
    const int ph = n * lineH + 14;
    const int py = tftHeight / 2 - ph / 2;
    tft.drawPixel(0, 0, 0);
    riftDrawPanel(px, py, pw, ph, accent);
    for (int k = 0; k < n; k++) {
        riftText(lines[k], px + 6 + (pw - 6) / 2, py + 7 + k * lineH, RA_CENTER, f, TFT_WHITE, bruceConfig.bgColor);
    }
}

// ---------------------------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------------------------

static String clip(const String &s, int maxChars) {
    if ((int)s.length() <= maxChars) return s;
    return s.substring(0, maxChars - 1) + ".";
}

static const char *describe(const String &name) {
    if (name == "Play") return "Snake, Dice, Casino and Flashlight";
    if (name == "Remote") return "Universal remotes and IR tools";
    if (name == "RF") return "Sub-GHz radio (CC1101)";
    if (name == "WiFi") return "WiFi tools";
    if (name == "BLE") return "Bluetooth tools";
    if (name == "Keys") return "USB and Bluetooth keyboard";
    if (name == "Files") return "Files and web upload";
    if (name == "Scripts") return "Run JavaScript files";
    if (name == "Clock") return "Clock and timer";
    if (name == "Tools") return "QR codes, mic and more";
    if (name == "Modules") return "Add-on hardware";
    if (name == "Setup") return "Settings and info";
    return "";
}

void riftDrawMainOrbit(int index, std::vector<Option> &options) {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int n = (int)options.size();
    if (n < 1) return;
    if (index < 0 || index >= n) index = 0;

    const int top = STATUS_BAR_HEIGHT - 1;
    const int bottom = tftHeight - m - 4;
    tft.fillRect(m + 3, top, tftWidth - 2 * (m + 3), bottom - top, bg);

    // orbit on the left
    int R = (bottom - top - 12) / 2;
    if (R > 42) R = 42;
    const int ocx = m + 8 + R + 6;
    const int ocy = top + 6 + R;
    tft.drawCircle(ocx, ocy, R, riftDim());

    for (int i = 0; i < n; i++) {
        float a = (i - index) * 6.2831853f / n; // selected one at the top
        int nx = ocx + (int)lroundf(sinf(a) * R), ny = ocy - (int)lroundf(cosf(a) * R);
        int dist = abs(i - index);
        if (dist > n / 2) dist = n - dist;
        if (i == index) {
            tft.fillCircle(nx, ny, 6, bg);
            tft.fillCircle(nx, ny, 5, pri);
            tft.drawCircle(nx, ny, 7, sec);
        } else {
            tft.fillCircle(nx, ny, dist == 1 ? 3 : 2, dist == 1 ? sec : riftDim());
        }
    }

    // inside the orbit: turning portal ring and the icon of the selected entry
    const int gr = R - 12;
    riftDrawPortalGlyph(ocx, ocy, gr, pri, sec, bg, (index * 37) % 360, true);
    MenuItemInterface *item = static_cast<MenuItemInterface *>(options[index].hoverPointer);
    const String name = item ? item->getName() : options[index].label;
    const int iconR = (gr * 20) / 30;
    if (!item || !riftDrawMenuIcon(name, ocx, ocy, iconR, pri, sec, bg)) {
        if (item) item->drawIconInBox(ocx, ocy, iconR * 2, pri, bg);
    }

    // info panel on the right: name (Orbitron), description (DejaVu), hint
    const int px = ocx + R + 16;
    const int pw = tftWidth - m - 8 - px;
    RiftFont nf = RF_TITLE;
    if (riftTextWidth(name, nf) > pw) nf = RF_BODY;
    const int nh = riftFontHeight(nf);
    riftText(riftFit(name, pw, nf), px, top + 4, RA_LEFT, nf, pri, bg);
    tft.drawFastHLine(px, top + 4 + nh + 2, pw, sec);

    String lines[4];
    const int ln = wrapLines(describe(name), pw, RF_SMALL, lines, 3);
    const int sh = riftFontHeight(RF_SMALL);
    for (int k = 0; k < ln; k++) riftText(lines[k], px, top + 4 + nh + 8 + k * (sh + 1), RA_LEFT, RF_SMALL, sec, bg);

    riftText(RIFT_HINT_OPEN, px, bottom - sh - 1, RA_LEFT, RF_SMALL, riftDim(), bg);
    riftText(String(index + 1) + "/" + String(n), tftWidth - m - 8, top - 1, RA_RIGHT, RF_SMALL, riftDim(), bg);
}

// ---------------------------------------------------------------------------------------------
// Universal Remotes progress screen
// ---------------------------------------------------------------------------------------------

void riftDrawRemoteProgress(const String &category, const String &command, int sent, int total, bool full) {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int top = STATUS_BAR_HEIGHT - 1;
    const int bottom = tftHeight - m - 4;
    const int R = (bottom - top - 8) / 2;
    const int cx = m + 10 + R, cy = top + 4 + R;
    const int px = cx + R + 14;
    const int pw = tftWidth - m - 8 - px;
    const int sh = riftFontHeight(RF_SMALL);

    if (full) {
        tft.fillRect(m + 3, top, tftWidth - 2 * (m + 3), bottom - top, bg);
        tft.drawArc(cx, cy, R, R - 6, 0, 360, riftDim(), bg);
        riftText(riftFit(category, pw, RF_SMALL), px, top + 2, RA_LEFT, RF_SMALL, sec, bg);
        RiftFont f = RF_TITLE;
        if (riftTextWidth(command, f) > pw) f = RF_BODY;
        const int h = riftFontHeight(f);
        riftText(riftFit(command, pw, f), px, top + 2 + sh + 2, RA_LEFT, f, pri, bg);
        tft.drawFastHLine(px, top + 2 + sh + 2 + h + 2, pw, sec);
        String lines[6];
        int n = wrapLines("Point the stick at your device. Hold the side button to stop.", pw, RF_SMALL, lines, 5);
        for (int k = 0; k < n; k++) riftText(lines[k], px, top + 2 + sh + h + 12 + k * (sh + 1), RA_LEFT, RF_SMALL, riftDim(), bg);
    }

    // progress ring (drawArc: 0 degrees is at 6 o'clock) and counter
    int pct = total > 0 ? (sent * 100) / total : 0;
    if (pct > 0) tft.drawArc(cx, cy, R, R - 6, 0, pct >= 100 ? 360 : pct * 360 / 100, pri, bg);
    tft.fillRect(cx - R + 10, cy - 16, 2 * R - 20, 34, bg);
    riftText(String(pct) + "%", cx, cy - 15, RA_CENTER, RF_BODY, pri, bg);
    riftText(String(sent) + " / " + String(total), cx, cy + 6, RA_CENTER, RF_SMALL, sec, bg);
}

// ---------------------------------------------------------------------------------------------
// Submenu
// ---------------------------------------------------------------------------------------------

// Small check mark for options that are switched on.
static void drawCheck(int x, int y, uint16_t col) {
    tft.drawLine(x, y + 5, x + 3, y + 8, col);
    tft.drawLine(x + 1, y + 5, x + 4, y + 8, col);
    tft.drawLine(x + 4, y + 8, x + 10, y, col);
    tft.drawLine(x + 5, y + 8, x + 11, y, col);
}

static uint16_t rowColor(const Option &o, bool selected) {
    if (!o.enabled) return (uint16_t)TFT_DARKGREY;
    if (o.hasColor) return o.color;
    return selected ? bruceConfig.priColor : bruceConfig.secColor;
}

void riftDrawSubmenu(int index, std::vector<Option> &options, const char *title) {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int n = (int)options.size();
    if (n < 1) return;
    if (index < 0 || index >= n) index = 0;

    const int sh = riftFontHeight(RF_SMALL), bh = riftFontHeight(RF_BODY);
    const int titleY = STATUS_BAR_HEIGHT - 1;
    const int contentTop = titleY + sh + 4;
    const int contentBottom = tftHeight - m - 5;

    tft.drawPixel(0, 0, 0);
    tft.fillRect(m + 3, titleY - 1, tftWidth - 2 * (m + 3), contentBottom - titleY + 2, bg);
    drawStatusBar();

    // header: marker + TITLE on the left, position on the right
    String t = String(title);
    t.toUpperCase();
    tft.drawCircle(BORDER_PAD_X + 3, titleY + sh / 2, 3, pri);
    tft.fillCircle(BORDER_PAD_X + 3, titleY + sh / 2, 1, sec);
    riftText(riftFit(t, tftWidth / 2, RF_SMALL), BORDER_PAD_X + 11, titleY, RA_LEFT, RF_SMALL, sec, bg);
    riftText(String(index + 1) + "/" + String(n), tftWidth - m - 10, titleY, RA_RIGHT, RF_SMALL, riftDim(), bg);

    const Option &cur = options[index];
    const int area = contentBottom - contentTop;
    const int middle = contentTop + area / 2;

    // -------------------------------------------------------- horizontal: one entry at a time
    if (bruceConfig.riftListLayout == 1) {
        const int boxX = m + 24, boxW = tftWidth - 2 * boxX;
        const int boxH = riftFontHeight(RF_TITLE) + 14;
        const int boxY = middle - boxH / 2 - 6;

        // arrows (dim when there is nothing to scroll to)
        const uint16_t ac = n > 1 ? pri : riftDim();
        const int ay = boxY + boxH / 2;
        for (int k = 0; k < 2; k++) {
            tft.drawLine(m + 16 + k, ay, m + 9 + k, ay - 7, ac);
            tft.drawLine(m + 16 + k, ay, m + 9 + k, ay + 7, ac);
            tft.drawLine(tftWidth - m - 16 - k, ay, tftWidth - m - 9 - k, ay - 7, ac);
            tft.drawLine(tftWidth - m - 16 - k, ay, tftWidth - m - 9 - k, ay + 7, ac);
        }

        tft.drawRoundRect(boxX, boxY, boxW, boxH, 8, rowColor(cur, true));
        tft.drawRoundRect(boxX + 1, boxY + 1, boxW - 2, boxH - 2, 7, riftDim());
        const int inner = boxW - 24 - (cur.selected ? 16 : 0);
        RiftFont f = RF_TITLE;
        if (riftTextWidth(cur.label, f) > inner) f = RF_BODY;
        if (riftTextWidth(cur.label, f) > inner) f = RF_SMALL;
        const int fh = riftFontHeight(f);
        const int cxText = boxX + boxW / 2 - (cur.selected ? 8 : 0);
        riftText(riftFit(cur.label, inner, f), cxText, boxY + (boxH - fh) / 2, RA_CENTER, f, rowColor(cur, true), bg);
        if (cur.selected) drawCheck(boxX + boxW - 22, boxY + boxH / 2 - 4, pri);

        // neighbours as small hints below the box
        const int hy = boxY + boxH + 6;
        if (n > 1) {
            const int hw = boxW / 2 - 6;
            riftText("< " + riftFit(options[(index - 1 + n) % n].label, hw - 14, RF_SMALL), boxX, hy, RA_LEFT, RF_SMALL, riftDim(), bg);
            riftText(riftFit(options[(index + 1) % n].label, hw - 14, RF_SMALL) + " >", boxX + boxW, hy, RA_RIGHT, RF_SMALL, riftDim(), bg);
        }

        // position: dots (up to 16 entries) or a bar
        const int py = contentBottom - 3;
        if (n <= 16) {
            const int gap = 9;
            const int x0 = tftWidth / 2 - ((n - 1) * gap) / 2;
            for (int i = 0; i < n; i++) {
                if (i == index) tft.fillCircle(x0 + i * gap, py, 3, pri);
                else tft.drawCircle(x0 + i * gap, py, 2, riftDim());
            }
        } else {
            const int bw = tftWidth - 2 * (m + 30);
            tft.drawFastHLine(m + 30, py, bw, riftDim());
            const int thumb = max(6, bw / n);
            tft.fillRect(m + 30 + (bw - thumb) * index / (n - 1), py - 2, thumb, 5, pri);
        }
        return;
    }

    // -------------------------------------------------------- vertical: rail with three rows
    const int pitch = bh + 8;
    const int above = (n >= 3 || (n == 2 && index == 1)) ? (index - 1 + n) % n : -1;
    const int below = (n >= 3 || (n == 2 && index == 0)) ? (index + 1) % n : -1;
    const bool showAbove = above >= 0 && middle - pitch - pitch / 2 >= contentTop - 2;
    const bool showBelow = below >= 0 && middle + pitch + pitch / 2 <= contentBottom + 2;

    const int railX = m + 14;
    const int pillX = m + 27;
    const int pillW = tftWidth - pillX - (m + 12);

    tft.drawFastVLine(
        railX, showAbove ? middle - pitch : middle, (showAbove ? pitch : 0) + (showBelow ? pitch : 0) + 1, riftDim()
    );

    auto drawRow = [&](int idx, int cy, bool selected) {
        const Option &o = options[idx];
        const uint16_t col = rowColor(o, selected);
        const int inner = pillW - 16 - (o.selected ? 16 : 0);
        RiftFont f = RF_BODY;
        if (riftTextWidth(o.label, f) > inner) f = RF_SMALL;
        if (selected) {
            tft.fillCircle(railX, cy, 4, bg);
            tft.drawCircle(railX, cy, 4, pri);
            tft.fillCircle(railX, cy, 1, sec);
            tft.drawFastHLine(railX + 5, cy, pillX - railX - 5, pri);
            tft.drawRoundRect(pillX, cy - pitch / 2, pillW, pitch, 6, pri);
            tft.drawRoundRect(pillX + 1, cy - pitch / 2 + 1, pillW - 2, pitch - 2, 5, riftDim());
        } else {
            tft.fillCircle(railX, cy, 2, bg);
            tft.drawCircle(railX, cy, 2, riftDim());
        }
        riftText(riftFit(o.label, inner, f), pillX + 8, cy - riftFontHeight(f) / 2, RA_LEFT, f, col, bg);
        if (o.selected) drawCheck(pillX + pillW - 18, cy - 4, selected ? pri : sec);
    };
    if (showAbove) drawRow(above, middle - pitch, false);
    if (showBelow) drawRow(below, middle + pitch, false);
    drawRow(index, middle, true);

    // scroll track on the right
    const int tx = tftWidth - m - 6;
    const int th = contentBottom - contentTop;
    tft.drawFastVLine(tx, contentTop, th, riftDim());
    const int thumb = max(6, th / n);
    const int ty = contentTop + (n > 1 ? (th - thumb) * index / (n - 1) : 0);
    tft.fillRect(tx - 1, ty, 3, thumb, pri);
}

// ---------------------------------------------------------------------------------------------
// Overview grid (MENU_TYPE_SUBMENU_GRID)
// ---------------------------------------------------------------------------------------------

void riftDrawOverviewGrid(int index, std::vector<Option> &options, const char *title) {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    const int m = BORDER_OFFSET_FROM_SCREEN_EDGE;
    const int n = (int)options.size();
    if (n < 1) return;
    if (index < 0 || index >= n) index = 0;

    const int sh = riftFontHeight(RF_SMALL);
    const int titleY = STATUS_BAR_HEIGHT - 1;
    const int contentTop = titleY + sh + 4;
    const int contentBottom = tftHeight - m - 5;

    tft.drawPixel(0, 0, 0);
    tft.fillRect(m + 3, titleY - 1, tftWidth - 2 * (m + 3), contentBottom - titleY + 2, bg);
    drawStatusBar();

    // header: same as riftDrawSubmenu (marker + title left, position right)
    String t = String(title);
    t.toUpperCase();
    tft.drawCircle(BORDER_PAD_X + 3, titleY + sh / 2, 3, pri);
    tft.fillCircle(BORDER_PAD_X + 3, titleY + sh / 2, 1, sec);
    riftText(riftFit(t, tftWidth / 2, RF_SMALL), BORDER_PAD_X + 11, titleY, RA_LEFT, RF_SMALL, sec, bg);
    riftText(String(index + 1) + "/" + String(n), tftWidth - m - 10, titleY, RA_RIGHT, RF_SMALL, riftDim(), bg);

    // grid: 2 columns, as many rows as the entries need, every cell always visible (no paging)
    const int cols = n > 2 ? 2 : 1;
    const int rows = (n + cols - 1) / cols;
    const int gap = 3;
    const int areaX = m + 5, areaW = tftWidth - 2 * areaX;
    const int areaY = contentTop, areaH = contentBottom - contentTop;
    const int cellW = (areaW - (cols - 1) * gap) / cols;
    const int cellH = (areaH - (rows - 1) * gap) / rows;

    for (int i = 0; i < n; i++) {
        const int col = i % cols, row = i / cols;
        const int x = areaX + col * (cellW + gap);
        const int y = areaY + row * (cellH + gap);
        const Option &o = options[i];
        const bool sel = (i == index);
        const uint16_t txtCol = rowColor(o, sel);

        if (sel) {
            tft.fillRoundRect(x, y, cellW, cellH, 5, bg);
            tft.drawRoundRect(x, y, cellW, cellH, 5, pri);
            tft.drawRoundRect(x + 1, y + 1, cellW - 2, cellH - 2, 4, riftDim());
        } else {
            tft.drawRoundRect(x, y, cellW, cellH, 5, riftDim());
        }

        RiftFont f = RF_SMALL;
        const int innerW = cellW - 10 - (o.selected ? 14 : 0);
        riftText(
            riftFit(o.label, innerW, f), x + cellW / 2, y + (cellH - riftFontHeight(f)) / 2, RA_CENTER, f,
            txtCol, bg
        );
        if (o.selected) drawCheck(x + cellW - 16, y + cellH / 2 - 4, sel ? pri : sec);
    }
}
