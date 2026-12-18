#pragma once
#include "../globals.h"
#define BORDER_OFFSET_FROM_SCREEN_EDGE 5
#define BORDER_PAD_X (LW * FP + 4)
#define STATUS_BAR_HEIGHT (LH * FM + 14)
#define MENU_TYPE_SUBMENU 1
#define MENU_TYPE_SUBMENU_GRID 3
int loopOptions(std::vector<Option> &o, unsigned char type, const char *title, int index = 0);
void drawStatusBar();
void progressHandler(int progress, size_t total, const String &message = "Running, Wait");
void displayError(const String &txt, bool waitKeyPress = false);
void displayTextLine(const String &txt, bool waitKeyPress = false);
void drawMainBorderWithTitle(const String &title, bool clear = true);
void drawMainBorder(bool clear = true);
