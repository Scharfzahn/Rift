#include "rift_apps.h"
#include "rift_font.h"
#include "rift_theme.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/scrollableTextArea.h"
#include "core/settings.h"
#include "core/utils.h"
#include <globals.h>

// Controls on the two-button M5StickS3 (same as Bruce):
//   M5 (front) short = Next, M5 long = Select, side short = Prev, side long = Esc (back).

// ============================ Snake ============================

void riftSnake() {
    const int C = 6;                  // cell size in px
    const int top = LH * FP + 8;      // score line
    const int cols = tftWidth / C, rows = (tftHeight - top) / C;
    const int ox = (tftWidth - cols * C) / 2, oy = top + (tftHeight - top - rows * C) / 2;
    const int maxLen = cols * rows;

    static uint8_t sx[1400], sy[1400]; // ring buffer of body cells (head at index `head`)
    if (maxLen > (int)sizeof(sx)) return;

    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    int best = 0;

    auto cell = [&](int x, int y, uint16_t col) { tft.fillRect(ox + x * C, oy + y * C, C - 1, C - 1, col); };

    while (true) {
        // ---- new round ----
        tft.fillScreen(bg);
        tft.drawRect(ox - 2, oy - 2, cols * C + 3, rows * C + 3, sec);
        int len = 3, head = 2, dir = 1, score = 0;
        for (int i = 0; i < len; i++) {
            sx[i] = cols / 2 - 2 + i;
            sy[i] = rows / 2;
        }
        int foodX = 0, foodY = 0;
        auto placeFood = [&]() {
            for (int tries = 0; tries < 200; tries++) {
                foodX = random(cols);
                foodY = random(rows);
                bool onSnake = false;
                for (int i = 0; i < len; i++) {
                    int idx = (head - i + maxLen) % maxLen;
                    if (sx[idx] == foodX && sy[idx] == foodY) {
                        onSnake = true;
                        break;
                    }
                }
                if (!onSnake) break;
            }
            cell(foodX, foodY, RIFT_VIOLET);
        };
        for (int i = 0; i < len; i++) cell(sx[i], sy[i], pri);
        placeFood();

        auto drawScore = [&]() {
            tft.setTextSize(FP);
            tft.setTextColor(pri, bg);
            tft.fillRect(0, 0, tftWidth, top - 2, bg);
            tft.setCursor(BORDER_OFFSET_FROM_SCREEN_EDGE, 2);
            tft.print("SNAKE  " + String(score) + "   best " + String(best));
        };
        drawScore();

        bool dead = false, paused = false;
        unsigned long last = millis();
        while (!dead) {
            if (check(EscPress)) return;
            if (check(SelPress)) paused = !paused;           // hold M5
            if (check(NextPress)) dir = (dir + 1) % 4;       // M5: turn right
            if (check(PrevPress)) dir = (dir + 3) % 4;       // side: turn left
            if (check(DownPress)) dir = (dir == 1 || dir == 3) ? 2 : dir;
            if (check(UpPress)) dir = (dir == 1 || dir == 3) ? 0 : dir;

            unsigned long stepMs = max(60, 150 - score * 4);
            if (paused || millis() - last < stepMs) {
                delay(5);
                continue;
            }
            last = millis();

            int nx = sx[head], ny = sy[head];
            if (dir == 0) ny--;
            else if (dir == 1) nx++;
            else if (dir == 2) ny++;
            else nx--;
            if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) break; // wall

            bool eat = (nx == foodX && ny == foodY);
            int tailIdx = (head - len + 1 + maxLen) % maxLen;
            for (int i = 0; i < (eat ? len : len - 1); i++) { // self collision (the tail cell moves away)
                int idx = (head - i + maxLen) % maxLen;
                if (sx[idx] == nx && sy[idx] == ny) dead = true;
            }
            if (dead) break;

            if (!eat) cell(sx[tailIdx], sy[tailIdx], bg);
            else {
                len++;
                score++;
                if (score > best) best = score;
                drawScore();
            }
            head = (head + 1) % maxLen;
            sx[head] = nx;
            sy[head] = ny;
            cell(nx, ny, pri);
            if (eat) {
                if (len >= maxLen) break; // board full: you won
                placeFood();
            }
        }

        // ---- game over ----
        tft.setTextColor(TFT_WHITE, bg);
        tft.setTextSize(FM);
        tft.fillRect(ox + C, oy + (rows * C) / 2 - 14, cols * C - 2 * C, 40, bg);
        tft.drawCentreString("GAME OVER", tftWidth / 2, oy + (rows * C) / 2 - 12, 1);
        tft.setTextSize(FP);
        tft.drawCentreString(RIFT_HINT_AGAIN, tftWidth / 2, oy + (rows * C) / 2 + 8, 1);
        while (true) {
            if (check(EscPress)) return;
            if (check(SelPress) || check(NextPress)) break;
            delay(10);
        }
    }
}

// ============================ Dice ============================

static void drawDie(int x, int y, int size, int value, uint16_t pri, uint16_t sec, uint16_t bg) {
    tft.fillRoundRect(x, y, size, size, size / 6, bg);
    tft.drawRoundRect(x, y, size, size, size / 6, pri);
    tft.drawRoundRect(x + 1, y + 1, size - 2, size - 2, size / 6, sec);
    const int a = size / 4, b = size / 2, c = size - size / 4;
    const int r = max(2, size / 10);
    auto pip = [&](int px, int py) { tft.fillCircle(x + px, y + py, r, pri); };
    if (value == 1 || value == 3 || value == 5) pip(b, b);
    if (value >= 2) {
        pip(a, a);
        pip(c, c);
    }
    if (value >= 4) {
        pip(c, a);
        pip(a, c);
    }
    if (value == 6) {
        pip(a, b);
        pip(c, b);
    }
}

void riftDice() {
    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    int count = 2;
    int vals[3] = {1, 1, 1};
    bool first = true;

    auto draw = [&]() {
        tft.fillScreen(bg);
        tft.drawRoundRect(5, 5, tftWidth - 10, tftHeight - 10, 5, sec);
        int size = min(56, (tftWidth - 20 - (count - 1) * 12) / count);
        int total = count * size + (count - 1) * 12;
        int x = (tftWidth - total) / 2, y = (tftHeight - size) / 2 - 6;
        for (int i = 0; i < count; i++) drawDie(x + i * (size + 12), y, size, vals[i], pri, sec, bg);
        tft.setTextSize(FP);
        tft.setTextColor(sec, bg);
        tft.drawCentreString(RIFT_HINT_DICE, tftWidth / 2, tftHeight - 18, 1);
        int sum = 0;
        for (int i = 0; i < count; i++) sum += vals[i];
        tft.setTextSize(FM);
        tft.setTextColor(pri, bg);
        tft.drawCentreString(first ? String("Roll!") : String("= ") + String(sum), tftWidth / 2, 9, 1);
    };
    draw();

    while (true) {
        if (check(EscPress)) return;
        if (check(PrevPress)) {
            count = count % 3 + 1;
            draw();
        }
        if (check(NextPress) || check(SelPress)) {
            first = false;
            for (int step = 0; step < 9; step++) { // little roll animation
                for (int i = 0; i < count; i++) vals[i] = random(1, 7);
                draw();
                delay(40 + step * 14);
            }
        }
        delay(10);
    }
}

// ============================ Casino ============================
//
// A classic 3-reel fruit machine. Each reel is a fixed 20-symbol strip (like a real slot machine);
// spinning advances through it and lands on an independently random stop per reel, staggered so the
// reels visibly stop one after another. The jackpot is three 7s ("777").

namespace {

enum CasinoSym { SYM_CHERRY, SYM_LEMON, SYM_ORANGE, SYM_GRAPE, SYM_BELL, SYM_SEVEN };

// Frequency in this strip is the odds: cherries/lemons common, bells rare, 7 rarest (1 in 20).
const uint8_t kReelStrip[] = {
    SYM_CHERRY, SYM_LEMON, SYM_ORANGE, SYM_CHERRY, SYM_GRAPE, SYM_LEMON, SYM_BELL, SYM_ORANGE,
    SYM_CHERRY, SYM_LEMON, SYM_GRAPE,  SYM_ORANGE, SYM_CHERRY, SYM_LEMON, SYM_BELL, SYM_GRAPE,
    SYM_ORANGE, SYM_CHERRY, SYM_LEMON, SYM_SEVEN,
};
constexpr int kStripLen = sizeof(kReelStrip) / sizeof(kReelStrip[0]);

const char *casinoSymName(int sym) {
    switch (sym) {
        case SYM_CHERRY: return "Cherry";
        case SYM_LEMON: return "Lemon";
        case SYM_ORANGE: return "Orange";
        case SYM_GRAPE: return "Grape";
        case SYM_BELL: return "Bell";
        default: return "7";
    }
}

// 3-of-a-kind multiplier (bet x this). Rarer fruit pays more; 7 is handled separately (jackpot).
int casinoPayout(int sym) {
    switch (sym) {
        case SYM_CHERRY: return 4;
        case SYM_LEMON: return 5;
        case SYM_ORANGE: return 8;
        case SYM_GRAPE: return 12;
        case SYM_BELL: return 25;
        default: return 0;
    }
}

// Hand-drawn fruit/bell icons in natural colours, centred at cx/cy within roughly an s x s box.
void drawCasinoSymbol(int cx, int cy, int s, int sym) {
    const uint16_t bg = bruceConfig.bgColor;
    switch (sym) {
        case SYM_CHERRY: {
            const uint16_t red = RIFT_RGB565(214, 40, 48), stem = RIFT_RGB565(70, 150, 75);
            const int r = max(3, (int)(s * 0.22f));
            const int lx = cx - (int)(s * 0.16f), ly = cy + (int)(s * 0.08f);
            const int rx = cx + (int)(s * 0.17f), ry = cy + (int)(s * 0.18f);
            tft.drawLine(cx, cy - (int)(s * 0.36f), lx, ly - r, stem);
            tft.drawLine(cx, cy - (int)(s * 0.36f), rx, ry - r, stem);
            tft.fillCircle(lx, ly, r, red);
            tft.fillCircle(rx, ry, r, red);
            tft.fillCircle(lx - r / 3, ly - r / 3, max(1, r / 4), TFT_WHITE);
            break;
        }
        case SYM_LEMON: {
            const uint16_t yellow = RIFT_RGB565(235, 205, 55), leaf = RIFT_RGB565(95, 170, 75);
            // a short, fat capsule reads as a lemon; a long thin one reads as a hot dog bun.
            const int rx = (int)(s * 0.15f), ry = (int)(s * 0.27f);
            tft.fillRect(cx - rx, cy - ry, 2 * rx, 2 * ry, yellow);
            tft.fillCircle(cx - rx, cy, ry, yellow);
            tft.fillCircle(cx + rx, cy, ry, yellow);
            tft.fillTriangle(
                cx + rx, cy - ry, cx + rx + (int)(s * 0.14f), cy - ry - (int)(s * 0.10f), cx + rx + 3, cy - ry + 4,
                leaf
            );
            break;
        }
        case SYM_ORANGE: {
            const uint16_t orange = RIFT_RGB565(240, 140, 40), leaf = RIFT_RGB565(90, 165, 75);
            tft.fillCircle(cx, cy, (int)(s * 0.32f), orange);
            tft.fillCircle(cx, cy - (int)(s * 0.30f), max(2, (int)(s * 0.06f)), leaf);
            break;
        }
        case SYM_GRAPE: {
            const uint16_t purple = RIFT_RGB565(135, 80, 165), stem = RIFT_RGB565(95, 165, 85);
            const int r = max(2, (int)(s * 0.11f));
            const float dx[] = {-0.18f, 0.0f, 0.18f, -0.09f, 0.09f, 0.0f};
            const float dy[] = {-0.02f, -0.02f, -0.02f, 0.16f, 0.16f, 0.32f};
            for (int i = 0; i < 6; i++) tft.fillCircle(cx + (int)(dx[i] * s), cy + (int)(dy[i] * s), r, purple);
            tft.drawLine(cx, cy - (int)(s * 0.30f), cx, cy - (int)(s * 0.12f), stem);
            break;
        }
        case SYM_BELL: {
            const uint16_t gold = RIFT_RGB565(230, 180, 60), dark = RIFT_RGB565(90, 60, 15);
            const int domeR = max(3, (int)(s * 0.22f));
            // rounded dome (not a sharp triangle) flaring out into a wider skirt at the bottom.
            tft.fillCircle(cx, cy - (int)(s * 0.06f), domeR, gold);
            tft.fillTriangle(
                cx - domeR, cy - (int)(s * 0.06f), cx + domeR, cy - (int)(s * 0.06f), cx - (int)(s * 0.28f),
                cy + (int)(s * 0.14f), gold
            );
            tft.fillTriangle(
                cx + domeR, cy - (int)(s * 0.06f), cx - domeR, cy - (int)(s * 0.06f), cx + (int)(s * 0.28f),
                cy + (int)(s * 0.14f), gold
            );
            tft.fillRect(cx - (int)(s * 0.28f), cy - (int)(s * 0.06f), (int)(s * 0.56f), (int)(s * 0.20f), gold);
            tft.fillRoundRect(cx - (int)(s * 0.32f), cy + (int)(s * 0.12f), (int)(s * 0.64f), (int)(s * 0.12f), 3, gold);
            tft.fillCircle(cx, cy + (int)(s * 0.30f), max(2, (int)(s * 0.06f)), dark);
            tft.fillCircle(cx, cy - (int)(s * 0.32f), max(1, (int)(s * 0.05f)), gold);
            break;
        }
        default: { // SYM_SEVEN
            const uint16_t gold = RIFT_RGB565(255, 196, 64);
            riftText("7", cx, cy - riftFontHeight(RF_TITLE) / 2, RA_CENTER, RF_TITLE, gold, bg);
            break;
        }
    }
}

struct CasinoResult {
    int multiplier;
    String message;
    uint16_t color;
};

CasinoResult casinoEvaluate(const int sym[3]) {
    if (sym[0] == SYM_SEVEN && sym[1] == SYM_SEVEN && sym[2] == SYM_SEVEN) {
        return {50, "JACKPOT 777!", RIFT_RGB565(255, 210, 60)};
    }
    if (sym[0] == sym[1] && sym[1] == sym[2]) {
        return {casinoPayout(sym[0]), String(casinoSymName(sym[0])) + " x3!", RIFT_MINT};
    }
    int sevens = (sym[0] == SYM_SEVEN) + (sym[1] == SYM_SEVEN) + (sym[2] == SYM_SEVEN);
    if (sevens == 2) return {2, "Two 7s!", RIFT_AMBER};
    return {0, "No win", riftDim()};
}

} // namespace

void riftCasino() {
    const int betOptions[] = {10, 50, 100, 500};
    const int betCount = 4;
    int betIdx = 1;
    long balance = 1000;
    const long startBalance = 1000;
    int sym[3] = {SYM_CHERRY, SYM_LEMON, SYM_BELL};
    String message = "Good luck!";
    uint16_t messageColor = bruceConfig.secColor;

    const uint16_t pri = bruceConfig.priColor, sec = bruceConfig.secColor, bg = bruceConfig.bgColor;
    const uint16_t gold = RIFT_RGB565(255, 206, 80);

    const int winW = min(70, (tftWidth - 40) / 3), winH = 50, gap = 6;
    const int totalW = winW * 3 + gap * 2;
    const int startX = (tftWidth - totalW) / 2;
    const int winY = 16;

    auto drawFrame = [&](bool spinning, const bool *landed) {
        tft.fillScreen(bg);
        riftText("CASINO", 6, 2, RA_LEFT, RF_SMALL, pri, bg);
        riftText(String(balance) + " cr", tftWidth - 6, 2, RA_RIGHT, RF_SMALL, gold, bg);

        for (int i = 0; i < 3; i++) {
            int x = startX + i * (winW + gap);
            bool land = landed && landed[i];
            tft.fillRoundRect(x, winY, winW, winH, 6, bg);
            tft.drawRoundRect(x, winY, winW, winH, 6, land ? pri : sec);
            if (land) tft.drawRoundRect(x + 1, winY + 1, winW - 2, winH - 2, 5, pri);
            drawCasinoSymbol(x + winW / 2, winY + winH / 2, min(winW, winH) - 8, sym[i]);
        }
        (void)spinning;

        riftText(message, tftWidth / 2, 70, RA_CENTER, RF_BODY, messageColor, bg);
        riftText(
            "< BET " + String(betOptions[betIdx]) + " >", tftWidth / 2, 94, RA_CENTER, RF_SMALL, sec, bg
        );
        riftText(RIFT_HINT_CASINO, tftWidth / 2, 112, RA_CENTER, RF_SMALL, riftDim(), bg);
    };
    drawFrame(false, nullptr);

    while (true) {
        if (check(EscPress)) return;
        if (check(PrevPress)) {
            betIdx = (betIdx + 1) % betCount;
            drawFrame(false, nullptr);
        }
        if (check(NextPress) || check(SelPress)) {
            int bet = betOptions[betIdx];
            if (bet > balance) {
                message = "Not enough credits!";
                messageColor = RIFT_RED;
                drawFrame(false, nullptr);
                delay(700);
                continue;
            }
            balance -= bet;
            message = "";

            int stop[3], idx[3];
            bool landed[3] = {false, false, false};
            for (int r = 0; r < 3; r++) {
                stop[r] = random(kStripLen);
                idx[r] = random(kStripLen);
            }
            const int stopFrame[3] = {14, 20, 27}; // staggered: reel 0 lands first, reel 2 last
            const int totalFrames = stopFrame[2];

            for (int frame = 1; frame <= totalFrames; frame++) {
                for (int r = 0; r < 3; r++) {
                    if (frame < stopFrame[r]) {
                        idx[r] = (idx[r] + 1) % kStripLen;
                        sym[r] = kReelStrip[idx[r]];
                    } else if (frame == stopFrame[r]) {
                        sym[r] = kReelStrip[stop[r]];
                        landed[r] = true;
                    }
                }
                drawFrame(frame < totalFrames, landed);
                delay(35 + frame); // gradual slow-down across the whole spin
            }

            int finalSym[3] = {(int)kReelStrip[stop[0]], (int)kReelStrip[stop[1]], (int)kReelStrip[stop[2]]};
            CasinoResult res = casinoEvaluate(finalSym);
            if (res.multiplier > 0) {
                long win = (long)bet * res.multiplier;
                balance += win;
                message = res.message + "  +" + String(win);
            } else {
                message = res.message;
            }
            messageColor = res.color;
            if (balance <= 0) {
                balance = startBalance;
                message = "Refilled!";
                messageColor = sec;
            }
            drawFrame(false, landed);
        }
        delay(10);
    }
}

// ============================ Flashlight ============================

void riftFlashlight() {
    struct Mode {
        const char *name;
        uint16_t color;
    };
    const Mode modes[] = {
        {"White", TFT_WHITE},
        {"Warm", RIFT_RGB565(255, 190, 110)},
        {"Red", TFT_RED},
        {"Violet", RIFT_VIOLET},
    };
    int mode = 0;
    int bright = 100;
    const int saved = bruceConfig.bright;

    auto draw = [&]() {
        tft.fillScreen(modes[mode].color);
        setBrightness(bright, false);
    };
    draw();

    while (true) {
        if (check(EscPress)) break;
        if (check(SelPress)) {
            mode = (mode + 1) % 4;
            draw();
        }
        if (check(NextPress)) {
            bright = min(100, bright + 20);
            draw();
        }
        if (check(PrevPress)) {
            bright = max(10, bright - 20);
            draw();
        }
        delay(10);
    }
    setBrightness(saved, false);
    tft.fillScreen(bruceConfig.bgColor);
}

// ============================ Info ============================

void riftInfo() {
    ScrollableTextArea area = ScrollableTextArea("RIFT INFO");

    area.addLine("RIFT " RIFT_VERSION);
    area.addLine("for " RIFT_DEVICE);
    area.addLine("");
    area.addLine("[CONTROLS]");
    area.addLine(RIFT_CTRL_1);
    area.addLine(RIFT_CTRL_2);
    area.addLine(RIFT_CTRL_3);
    area.addLine(RIFT_CTRL_4);
    area.addLine("");
    area.addLine("[MEMORY]");
    area.addLine("Heap free: " + formatBytes(ESP.getFreeHeap()));
    if (psramFound()) area.addLine("PSRAM free: " + formatBytes(ESP.getFreePsram()));
    area.addLine("");
    area.addLine("[STORAGE]");
    area.addLine("Flash total: " + formatBytes(LittleFS.totalBytes()));
    area.addLine("Flash used : " + formatBytes(LittleFS.usedBytes()));
    area.addLine("");
    area.addLine("[LEGAL]");
    area.addLine("Open source, AGPL-3.0");
    area.addLine("Use only on your own");
    area.addLine("devices or with consent.");
    area.show();
}
