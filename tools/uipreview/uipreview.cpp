// Draws Rift's real UI functions (main menu, icons, submenu, dialogs, status bar) against a mock display and
// prints every drawing call. render.py turns the output into PNGs.
//   ./run.sh   (needs g++ and python3 with Pillow)
#include <cstring>
#include "../hostcheck/Arduino.h"
#include "../hostcheck/globals.h"
#include "../hostcheck/MenuItemInterface.h"
#include "../hostcheck/core/display.h"
#include "../../overlay/src/modules/rift/rift_font.cpp"
#include "../../overlay/src/modules/rift/rift_theme.cpp"
#include "../../overlay/src/modules/rift/rift_icons.cpp"
#include "../../overlay/src/modules/rift/rift_apps.cpp"
#include "../../overlay/src/modules/rift/rift_casino.cpp"

TftStub tft;
volatile int tftWidth = 240, tftHeight = 135;
BruceCfg bruceConfig = {RIFT_CYAN, RIFT_VIOLET, 0, 100};
std::vector<Option> options;
volatile bool NextPress, PrevPress, UpPress, DownPress, SelPress, EscPress, AnyKeyPress;
void setBrightness(unsigned char, bool) {}
String formatBytes(unsigned long n) { return String(n) + " B"; }

struct FakeItem : MenuItemInterface {
    FakeItem(const char *n) : MenuItemInterface(n) {}
    void optionsMenu() override {}
    void drawIcon(float) override {}
    bool hasTheme() override { return false; }
    const String &themePath() override { static String s; return s; }
};

static int gBattery = 80;
static bool gWifi = true, gBle = false, gCharging = false;

// Stand-in for Bruce's drawStatusBar(): calls Rift's frame + status bar.
void drawStatusBar() {
    riftDrawFrame();
    riftDrawStatusBar(gBattery, gCharging, gWifi, gBle);
}

static void scene(const char *name) {
    printf("SCENE %s\n", name);
    tft.fillScreen(0);
}

// Same call Bruce's displayRedStripe() makes (see patches/0001-*.patch).
static void dialog(const char *name, const char *text, uint16_t accent) {
    scene(name);
    riftDialog(text, accent);
}

static std::vector<Option> opts(std::initializer_list<const char *> l) {
    std::vector<Option> v;
    for (auto s : l) v.push_back({s, nullptr});
    return v;
}

int main() {
    const char *names[] = {"Play", "Remote", "WiFi", "BLE", "Keys", "Files", "Scripts", "Clock", "Tools", "Modules", "Setup"};
    const int n = sizeof(names) / sizeof(names[0]);
    std::vector<FakeItem> items;
    for (int i = 0; i < n; i++) items.emplace_back(names[i]);
    for (int i = 0; i < n; i++) {
        char sc[64];
        snprintf(sc, sizeof sc, "main_%02d_%s", i, names[i]);
        scene(sc);
        options.clear();
        for (int k = 0; k < n; k++) {
            Option o;
            o.label = names[k];
            o.hoverPointer = &items[k];
            options.push_back(o);
        }
        drawStatusBar();
        riftDrawMainOrbit(i, options);
    }

    auto sub = [&](const char *name, const char *title, std::vector<Option> o, int idx) {
        scene(name);
        options = o;
        riftDrawSubmenu(idx, options, title);
    };
    // MENU_TYPE_SUBMENU_GRID: every entry visible at once (BLE Spam's attack list, Universal Remotes).
    auto grid = [&](const char *name, const char *title, std::vector<Option> o, int idx) {
        scene(name);
        options = o;
        riftDrawOverviewGrid(idx, options, title);
    };
    sub("sub_wifi", "WiFi", opts({"Connect to Wifi", "Start WiFi AP", "Wifi Atks", "Evil Portal", "NetCut", "Sniffer"}), 2);
    sub("sub_wifi_top", "WiFi", opts({"Connect to Wifi", "Start WiFi AP", "Wifi Atks", "Evil Portal"}), 0);
    sub("sub_two", "Clock", opts({"Timer", "Back"}), 0);
    sub("sub_keys", "Keys", opts({"BadUSB", "USB Keyboard", "Bad BLE", "BLE Keyboard", "USB Clicker", "USB U2F", "Back"}), 2);
    sub("sub_long", "Others", opts({"QRCodes", "Megalodon", "Microphone", "BadUSB & HID with long name", "iButton"}), 3);
    {
        std::vector<Option> o = opts({"Snake", "Dice", "Flashlight", "Back"});
        o[1].enabled = false;
        sub("sub_disabled", "Play", o, 2);
    }

    {
        std::vector<Option> o = opts({"Connect to Wifi", "Start WiFi AP", "Wifi Atks", "Evil Portal", "NetCut", "Listen TCP", "Client TCP", "SOCKS4 Proxy", "TelNET", "SSH", "Sniffer", "Channel Analyzer", "Scan Hosts", "Wireguard"});
        sub("sub_net_page1", "Net", o, 1);
        sub("sub_net_page2", "Net", o, 8);
        sub("sub_modules", "Modules", opts({"RF", "NRF24", "LoRa", "FM", "Ethernet", "GPS", "RFID", "Wire Tools", "Back"}), 4);
        grid("sub_remote_cats", "Universal Remotes", opts({"TVs", "Audio", "Air Con", "Projectors", "Fans", "LEDs", "Monitors", "Blu-ray/DVD", "Digital Signs", "Back"}), 0);
    }
    grid("sub_remote_cmds", "TVs", opts({"Power", "Volume +", "Volume -", "Channel +", "Channel -", "Mute", "Back"}), 1);

    scene("remote_start");
    drawStatusBar();
    riftDrawRemoteProgress("TVs", "Power", 0, 324, true);
    scene("remote_progress");
    drawStatusBar();
    riftDrawRemoteProgress("TVs", "Power", 0, 324, true);
    riftDrawRemoteProgress("TVs", "Power", 118, 324, false);

    dialog("dlg_error", "SD card needed", TFT_RED);
    dialog("dlg_info", "Reading TVs...", TFT_BLUE);
    dialog("dlg_success", "Done", TFT_DARKGREEN);
    dialog("dlg_warning", "Low battery", TFT_YELLOW);
    dialog("dlg_text", "Sending..", bruceConfig.priColor);
    dialog("dlg_long", "Copy sd_card/RiftIR from the repo onto the SD card, under /RiftIR/Universal.", TFT_BLUE);

    // Colors (Setup -> Colors -> Primary/Secondary): named palette, each entry drawn in its own colour.
    auto colorOpts = [](uint16_t current) {
        struct C {
            const char *name;
            uint16_t v;
        };
        static const C palette[] = {
            {"Default", 0x471F}, {"White", 0xFFFF},      {"Red", 0xF800},  {"Orange", 0xFC40},
            {"Yellow", 0xFFE0},  {"Lime Green", 0xBFE0}, {"Green", 0x07E0}, {"Dark Green", 0x0620},
            {"Light Blue", 0x96FE}, {"Blue", 0x001F},    {"Purple", 0x7819}, {"Magenta", 0xF81F},
        };
        std::vector<Option> v;
        for (auto &c : palette) v.push_back(Option(c.name, nullptr, c.v == current, nullptr, nullptr, false, true, true, c.v));
        return v;
    };
    {
        std::vector<Option> o = colorOpts(RIFT_CYAN);
        sub("sub_colors_primary", "Primary Color", o, 0);
    }
    bruceConfig.riftListLayout = 1;
    {
        std::vector<Option> o = colorOpts(RIFT_VIOLET);
        sub("sub_colors_horizontal", "Secondary Color", o, 9); // "Blue" selected, horizontal layout
    }
    bruceConfig.riftListLayout = 0;

    // List Layout toggle itself, and the same submenu (WiFi) in horizontal mode for comparison.
    sub("sub_list_layout", "List Layout", opts({"Vertical (rail)", "Horizontal (1/pg)"}), 0);
    sub("sub_font", "Font", opts({"Rift", "Minimal"}), 0);

    // BLE Spam's attack-type list: now the overview grid (every entry visible, no scrolling), see
    // the rewritten bleSpamListLoop() in patches/0001-*.patch. The device/message list below it
    // stays the normal rail submenu, since that one varies a lot in length.
    grid("sub_blespam_attack", "BLE Spam",
         opts({"Apple Pairing Prompt", "Apple Action Modal", "Apple Not Your Device", "Android Device Alert",
               "Windows Swift Pair", "Samsung", "BLE Beacon", "Random / All"}),
         0);
    sub("sub_blespam_device", "Apple Pairing Prompt > Device",
        opts({"Random / All", "AirPods", "AirPods Pro", "AirPods Max", "AirTag", "Apple Pencil"}), 1);
    bruceConfig.riftListLayout = 1;
    sub("sub_wifi_horizontal", "WiFi", opts({"Connect to Wifi", "Start WiFi AP", "Wifi Atks", "Evil Portal", "NetCut", "Sniffer"}), 2);
    bruceConfig.riftListLayout = 0;

    gBattery = 12; gWifi = false; gBle = false;
    scene("status_low_battery_no_wifi");
    drawStatusBar();
    gBattery = 100; gWifi = true; gBle = true;
    scene("status_full_wifi_ble");
    drawStatusBar();
    gBattery = 64; gCharging = true; gWifi = true; gBle = false;
    scene("status_charging");
    drawStatusBar();

    // Casino: drives the real game with a fake clock. Spins until it has seen a normal win too.
    {
        RiftCasino game;
        game.begin();
        scene("casino_idle");
        game.drawScreen();
        uint32_t now = 1000;
        srand(7);
        scene("casino_spinning");
        game.drawScreen();
        game.spin(now);
        game.update(now + 450);
        game.update(now + 1150);
        scene("casino_landing");
        game.drawScreen();
        game.update(now + 1700);
        for (now += 1150; game.spinning(); now += 30) game.update(now);
        scene("casino_result");
        game.drawScreen();
        game.update(now + 500);
    }
    return 0;
}
