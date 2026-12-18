#ifndef __RIFT_MENU_H__
#define __RIFT_MENU_H__

#include <MenuItemInterface.h>
#include <functional>

// "Play" entry of the main menu: Rift's built-in apps.
class RiftMenu : public MenuItemInterface {
public:
    RiftMenu() : MenuItemInterface("Play") {}

    void optionsMenu(void);
    void drawIcon(float scale);
    bool hasTheme() { return false; }
    const String &themePath() override {
        static const String none = "";
        return none;
    }
};

// A main menu entry that simply runs a function (used for Rift's own groupings such as "Keys" and "Modules").
class RiftEntry : public MenuItemInterface {
public:
    explicit RiftEntry(const char *name) : MenuItemInterface(name) {}

    void setAction(std::function<void()> fn) { _fn = fn; }
    void optionsMenu(void) override {
        if (_fn) _fn();
    }
    void drawIcon(float scale) override;
    bool hasTheme() override { return false; }
    const String &themePath() override {
        static const String none = "";
        return none;
    }

private:
    std::function<void()> _fn;
};

// "Keys": every keyboard / HID function (USB and Bluetooth) in one place.
void riftKeysMenu();

#endif
