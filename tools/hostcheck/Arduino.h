// Minimal Arduino/TFT stubs so the Rift sources can be syntax-checked on a PC (no firmware build needed).
#pragma once
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string>
#include <algorithm>
#include <functional>
#include <vector>
using std::max;
using std::min;
#define max(a, b) ((a) > (b) ? (a) : (b))
#define min(a, b) ((a) < (b) ? (a) : (b))
#undef max
#undef min
struct String : std::string {
    String() {}
    String(const char *s) : std::string(s) {}
    String(const std::string &s) : std::string(s) {}
    String(int v) : std::string(std::to_string(v)) {}
    String substring(unsigned a, unsigned b = 0xFFFF) const { return String(substr(a, b == 0xFFFF ? npos : b - a)); }
    int indexOf(char c) const { return (int)find(c); }
    int lastIndexOf(char c, unsigned from) const { return (int)rfind(c, from); }
    void trim() {}
    bool startsWith(const char *p) const { return rfind(p, 0) == 0; }
    bool equalsIgnoreCase(const String &o) const { return *this == o; }
    int toInt() const { return atoi(c_str()); }
    String &operator+=(const String &o) { append(o); return *this; }
    void replace(const char *a, const char *b) { size_t p = 0; while ((p = find(a, p)) != npos) { std::string::replace(p, strlen(a), b); p += strlen(b); } }
    void remove(unsigned i) { erase(i); }
    void toUpperCase() { for (auto &c : *this) c = toupper(c); }
    String operator+(const String &o) const { return String(std::string(*this) + std::string(o)); }
    String operator+(const char *o) const { return String(std::string(*this) + o); }
    friend String operator+(const char *a, const String &b) { return String(std::string(a) + std::string(b)); }
};
#define FILE_READ "r"
#define TFT_WHITE 0xFFFF
#define TFT_BLACK 0x0000
#define TFT_RED 0xF800
#define TL_DATUM 0
#define TC_DATUM 1
#define TFT_YELLOW 0xFFE0
#define TFT_BLUE 0x001F
#define TFT_DARKGREEN 0x03E0
#define TFT_DARKGREY 0x7BEF
#define LH 8
#define LW 6
#define FP 1
#define FM 2
#define FG 3
#define BRUCE_VERSION "dev"
inline long random(long m) { return rand() % m; }
inline long random(long a, long b) { return a + rand() % (b - a); }
inline void delay(unsigned long) {}
inline unsigned long millis() { return 0; }
#include <stdio.h>
#include <stdarg.h>
// Every drawing call is printed as one text line ("op args"); tools/uipreview/render.py replays them.
struct TftStub {
    int size = 1, datum = 0;
    uint16_t fg = 0xFFFF, bg = 0;
    static void op(const char *name, const char *fmt, ...) {
        printf("%s ", name);
        va_list ap;
        va_start(ap, fmt);
        vprintf(fmt, ap);
        va_end(ap);
        printf("\n");
    }
    void fillScreen(uint16_t c) { op("fillScreen", "%d", c); }
    void fillRect(int x, int y, int w, int h, uint16_t c) { op("fillRect", "%d %d %d %d %d", x, y, w, h, c); }
    void drawRect(int x, int y, int w, int h, uint16_t c) { op("drawRect", "%d %d %d %d %d", x, y, w, h, c); }
    void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) { op("drawRoundRect", "%d %d %d %d %d %d", x, y, w, h, r, c); }
    void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) { op("fillRoundRect", "%d %d %d %d %d %d", x, y, w, h, r, c); }
    void drawFastHLine(int x, int y, int w, uint16_t c) { op("drawFastHLine", "%d %d %d %d", x, y, w, c); }
    void drawFastVLine(int x, int y, int h, uint16_t c) { op("drawFastVLine", "%d %d %d %d", x, y, h, c); }
    void drawPixel(int x, int y, uint16_t c) { op("drawPixel", "%d %d %d", x, y, c); }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t c) { op("drawLine", "%d %d %d %d %d", x0, y0, x1, y1, c); }
    void drawWideLine(float x0, float y0, float x1, float y1, float w, uint16_t c, uint16_t) { op("drawWideLine", "%f %f %f %f %f %d", x0, y0, x1, y1, w, c); }
    void drawCircle(int x, int y, int r, uint16_t c) { op("drawCircle", "%d %d %d %d", x, y, r, c); }
    void fillCircle(int x, int y, int r, uint16_t c) { op("fillCircle", "%d %d %d %d", x, y, r, c); }
    void drawArc(int x, int y, int r, int ir, int a0, int a1, uint16_t c, uint16_t, bool = true) { op("drawArc", "%d %d %d %d %d %d %d", x, y, r, ir, a0, a1, c); }
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) { op("fillTriangle", "%d %d %d %d %d %d %d", x0, y0, x1, y1, x2, y2, c); }
    void setTextSize(int s) { size = s; }
    void setTextColor(uint16_t f, uint16_t b = 0) { fg = f; bg = b; }
    void setTextDatum(int d) { datum = d; }
    int cx = 0, cy = 0;
    void setCursor(int x, int y) { cx = x; cy = y; }
    int getCursorX() const { return cx; }
    int getCursorY() const { return cy; }
    // Mirrors real firmware usage of tft.setCursor(x, y) + tft.print(s): left-aligned at the
    // cursor, in the colour/size last set (this is how riftText's non-M5GFX fallback draws text).
    void print(const String &s) { text("str", s, cx, cy); }
    void println(const String &s) { print(s); }
    int textFontDummy = 0;
    void text(const char *mode, const String &s, int x, int y) { op("text", "%s %d %d %d %d %d %d %s", mode, x, y, size, datum, fg, bg, s.c_str()); }
    void drawString(const String &s, int x, int y, int = 1) { text("str", s, x, y); }
    void drawCentreString(const String &s, int x, int y, int = 1) { text("centre", s, x, y); }
    void drawRightString(const String &s, int x, int y, int = 1) { text("right", s, x, y); }
    void pushImage(int x, int y, int w, int h, uint16_t *d) {
        printf("pushImage %d %d %d %d ", x, y, w, h);
        for (int i = 0; i < w * h; i++) printf("%04x", d[i]);
        printf("\n");
    }
    int width() { return 240; }
    int height() { return 135; }
};
extern TftStub tft;
extern volatile int tftWidth, tftHeight;
// FreeRTOS stubs (rift_boot.cpp)
typedef void *SemaphoreHandle_t;
typedef int BaseType_t;
#define pdTRUE 1
#define pdPASS 1
#define portMAX_DELAY 0xFFFFFFFF
#define portTICK_PERIOD_MS 1
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return (void *)1; }
inline BaseType_t xSemaphoreTake(SemaphoreHandle_t, unsigned) { return pdTRUE; }
inline BaseType_t xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }
inline BaseType_t xTaskCreatePinnedToCore(void (*)(void *), const char *, unsigned, void *, int, void *, int) { return pdPASS; }
inline void vTaskDelay(unsigned) {}
inline void vTaskDelete(void *) {}

struct EspStub { unsigned getFreeHeap() { return 0; } unsigned getFreePsram() { return 0; } };
extern EspStub ESP;
