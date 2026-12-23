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
