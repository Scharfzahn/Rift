#include "RiftMenu.h"
#include "core/display.h"
#include "core/utils.h"
#include "modules/badusb_ble/ducky_typer.h"
#include "modules/others/clicker.h"
#include "modules/others/u2f.h"
#include "modules/rift/rift_apps.h"
#include "modules/rift/rift_theme.h"

void RiftMenu::optionsMenu() {
    options = {
        {"Snake",      riftSnake      },
        {"Dice",       riftDice       },
        {"Casino",     riftCasino     },
        {"Flashlight", riftFlashlight },
    };
    addOptionToMainMenu();

    loopOptions(options, MENU_TYPE_SUBMENU, "Play");
}

void RiftMenu::drawIcon(float scale) {
    clearIconArea();
    riftDrawMenuIcon(
        "Play", iconCenterX, iconCenterY, (int)(scale * 24), bruceConfig.priColor, bruceConfig.secColor, bruceConfig.bgColor
    );
}

void RiftEntry::drawIcon(float scale) {
    clearIconArea();
    riftDrawMenuIcon(
        getName(), iconCenterX, iconCenterY, (int)(scale * 24), bruceConfig.priColor, bruceConfig.secColor, bruceConfig.bgColor
    );
}

void riftKeysMenu() {
    int selected = 0;
    while (true) {
        bool back = false;
        options = {
            {"BadUSB",       []() { ducky_setup(hid_usb, false); }   },
            {"USB Keyboard", []() { ducky_keyboard(hid_usb, false); }},
            {"Bad BLE",      []() { ducky_setup(hid_ble, true); }    },
            {"BLE Keyboard", []() { ducky_keyboard(hid_ble, true); } },
#ifdef USB_as_HID
            {"USB Clicker",  clicker_setup                           },
            {"USB U2F",      u2f_setup                               },
#endif
        };
        const int n = (int)options.size();
        options.push_back({"Back", [&]() { back = true; }});
        selected = loopOptions(options, MENU_TYPE_SUBMENU, "Keys", selected);
        if (back || selected < 0 || selected >= n) return;
        if (returnToMenu) return; // `options` is reused by the nested menus
    }
}
