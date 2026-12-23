// Rift - visual identity: palette, frame, main menu, menu icons, lists, dialogs.
// Everything the user sees is drawn by these functions instead of Bruce's own widgets.
#pragma once
#include <Arduino.h>
#include <vector>

class MenuItemInterface;
struct Option;

// Rift palette (RGB565)
#define RIFT_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define RIFT_CYAN RIFT_RGB565(70, 224, 255)    // primary accent
#define RIFT_VIOLET RIFT_RGB565(155, 77, 255)  // secondary accent
#define RIFT_RED RIFT_RGB565(255, 70, 120)     // errors
#define RIFT_AMBER RIFT_RGB565(255, 190, 70)   // warnings
#define RIFT_MINT RIFT_RGB565(80, 240, 170)    // success
#define RIFT_VERSION "1.1.1"

// Device name and control hints shown on screen; they depend on the board's buttons.
#if defined(T_EMBED_1101)
#define RIFT_DEVICE "LilyGO T-Embed CC1101"
#define RIFT_HINT_REMOTE "Point it at your device. Press the back button to stop."
#define RIFT_HINT_OPEN "press: open"
#define RIFT_HINT_AGAIN "press = again   back = exit"
#define RIFT_HINT_DICE "press: roll  turn: dice  back: exit"
#define RIFT_HINT_CASINO "press: spin   turn: bet   back: exit"
#define RIFT_CTRL_1 "Turn right: next"
#define RIFT_CTRL_2 "Press     : select"
#define RIFT_CTRL_3 "Turn left : previous"
#define RIFT_CTRL_4 "Back key  : back"
#elif defined(ARDUINO_M5STICK_C_PLUS2)
// Three buttons: M5 (front) = select, side = next, power = previous, power + side = back.
#define RIFT_DEVICE "M5StickC Plus2"
#define RIFT_HINT_REMOTE "Point the stick at your device. Press power + side to stop."
#define RIFT_HINT_OPEN "M5: open"
#define RIFT_HINT_AGAIN "M5 = again   PWR+side = exit"
#define RIFT_HINT_DICE "M5: roll  PWR: dice  PWR+side: exit"
#define RIFT_HINT_CASINO "M5: spin   PWR: bet   PWR+side: exit"
#define RIFT_CTRL_1 "Side      : next"
#define RIFT_CTRL_2 "M5        : select"
#define RIFT_CTRL_3 "Power     : previous"
#define RIFT_CTRL_4 "Power+side: back"
#else
#define RIFT_DEVICE "M5StickS3"
#define RIFT_HINT_REMOTE "Point the stick at your device. Hold the side button to stop."
#define RIFT_HINT_OPEN "hold M5: open"
#define RIFT_HINT_AGAIN "M5 = again   hold side = exit"
#define RIFT_HINT_DICE "M5: roll  side: dice  hold side: exit"
#define RIFT_HINT_CASINO "M5: spin   Side: bet   hold Side: exit"
#define RIFT_CTRL_1 "M5 short  : next"
#define RIFT_CTRL_2 "M5 hold   : select"
#define RIFT_CTRL_3 "Side short: previous"
#define RIFT_CTRL_4 "Side hold : back"
#endif

// Colours follow the user's choice (Setup -> Colors): bruceConfig.priColor / secColor.
uint16_t riftBlend(uint16_t a, uint16_t b, int t256); // 0 = a, 256 = b
uint16_t riftDim();                                    // secondary colour darkened: rails, hints, inactive outlines

// Frame + separator used by drawStatusBar(): violet outline, cyan corner brackets
// and a small portal glyph on the separator line.
void riftDrawFrame();

// Portal glyph (concentric broken rings + core) centred at cx/cy with radius r.
// `simple` leaves the inside free (used as a frame around menu icons).
void riftDrawPortalGlyph(
    int cx, int cy, int r, uint16_t pri, uint16_t sec, uint16_t bg, int rotation = 0, bool simple = false
);

// Rift's own line icon for a main menu entry (by menu name). Returns false for unknown names.
// r = half size of the icon box.
bool riftDrawMenuIcon(const String &name, int cx, int cy, int r, uint16_t pri, uint16_t sec, uint16_t bg);

// Status bar: WiFi symbol (left, only while WiFi is on), "RIFT" in the middle, battery (right).
void riftDrawStatusBar(int battery, bool charging, bool wifiOn, bool bleOn);

// Main menu "orbit": all entries sit as nodes on a ring that turns so the selected one is on top;
// its icon is in the middle and name + description are on the right.
void riftDrawMainOrbit(int index, std::vector<Option> &options);

// Universal Remotes: full screen progress while one command is sent to every device of a database.
// Message panel with wrapped text in Rift's font (errors, info, progress). Accent as in riftDrawPanel().
void riftDialog(const String &text, uint16_t accent);

void riftDrawRemoteProgress(const String &category, const String &command, int sent, int total, bool full);

// Submenu: left rail with nodes, selected entry in a cyan pill, dim neighbours, scroll track.
void riftDrawSubmenu(int index, std::vector<Option> &options, const char *title);

// Overview grid (MENU_TYPE_SUBMENU_GRID): every entry visible at once, as a grid of chips, instead
// of a few at a time. For small, fixed-count lists (a handful of named categories) where seeing all
// the choices matters more than a big readable type size.
void riftDrawOverviewGrid(int index, std::vector<Option> &options, const char *title);

// Message panel (errors, info, progress): dark panel, accent bar and corner ticks.
// `accent` is the colour the caller asked for (red/yellow/blue/green/priColor); it is mapped to the Rift palette.
void riftDrawPanel(int x, int y, int w, int h, uint16_t accent);

// Battery pill with segments (status bar).
void riftDrawBatteryIcon(int x, int y, int w, int h, int percent, uint16_t color);

// Small markers left and right of a screen title.
void riftTitleMarks(int xCenter, int textW, int y);
