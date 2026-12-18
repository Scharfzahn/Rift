#pragma once
#include "globals.h"
class MenuItemInterface {
public:
    MenuItemInterface(const char *n) : _name(n) {}
    virtual ~MenuItemInterface() = default;
    virtual void optionsMenu(void) = 0;
    virtual void drawIcon(float scale = 1) = 0;
    virtual bool hasTheme() = 0;
    virtual const String &themePath() = 0;
    String getName() const { return String(_name); }
    void clearIconArea() {}
    void drawIconInBox(int, int, int, uint16_t, uint16_t) {}
    int iconCenterX = 0, iconCenterY = 0;
private:
    const char *_name;
};
