#include "rift_universal.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/sd_functions.h"
#include "modules/ir/TV-B-Gone.h"
#include "modules/ir/custom_ir.h"
#include "modules/rift/rift_theme.h"
#include <globals.h>

#define RIFT_UNIVERSAL_DIR "/RiftIR/Universal"

namespace {

struct Category {
    const char *label;
    const char *file;
};
const Category kCategories[] = {
    {"TVs",         "tv.ir"          },
    {"Audio",       "audio.ir"       },
    {"Air Con",     "ac.ir"          },
    {"Projectors",  "projectors.ir"  },
    {"Fans",        "fans.ir"        },
    {"LEDs",        "leds.ir"        },
    {"Monitors",    "monitor.ir"     },
    {"Blu-ray/DVD", "bluray_dvd.ir"  },
    {"Digital Signs", "digital_sign.ir"},
};

struct CmdCount {
    String name;
    int count;
};

// Readable names for the command ids used in the databases.
String friendly(const String &id) {
    struct Pair {
        const char *id, *label;
    };
    static const Pair names[] = {
        {"Power", "Power"},           {"Power_on", "Power on"},     {"Power_off", "Power off"},
        {"Off", "Off"},               {"Vol_up", "Volume +"},       {"Vol_dn", "Volume -"},
        {"Mute", "Mute"},             {"Ch_next", "Channel +"},     {"Ch_prev", "Channel -"},
        {"Brightness_up", "Brighter"}, {"Brightness_dn", "Darker"}, {"Speed_up", "Faster"},
        {"Speed_dn", "Slower"},       {"Rotate", "Oscillate"},      {"Mode", "Mode"},
        {"Timer", "Timer"},           {"Cool_hi", "Cool high"},     {"Cool_lo", "Cool low"},
        {"Heat_hi", "Heat high"},     {"Heat_lo", "Heat low"},      {"Dh", "Dehumidify"},
        {"Prev", "Previous"},         {"Next", "Next"},             {"Play", "Play"},
        {"Pause", "Pause"},           {"Eject", "Eject"},           {"Subtitle", "Subtitles"},
        {"Ok", "OK"},                 {"POWER", "Power"},           {"SOURCE", "Source"},
        {"MENU", "Menu"},             {"EXIT", "Exit"},             {"PLAY", "Play"},
        {"STOP", "Stop"},
    };
    for (const auto &p : names) {
        if (id.equalsIgnoreCase(p.id)) return String(p.label);
    }
    String out = id;
    out.replace("_", " ");
    return out;
}

// Where the databases live: the flash filesystem (LittleFS, written together with the firmware image)
// first, an SD card as the alternative for devices that have one.
FS *databaseFs() {
    if (LittleFS.exists(RIFT_UNIVERSAL_DIR)) return &LittleFS;
    if (setupSdCard() && SD.exists(RIFT_UNIVERSAL_DIR)) return &SD;
    return nullptr;
}

// Streams a Flipper-style .ir file and calls `cb` for every complete signal block.
// `cb` returns false to stop reading.
template <typename F> void forEachSignal(FS &fs, const String &path, F cb) {
    File f = fs.open(path, FILE_READ);
    if (!f) return;
    IRCode cur;
    bool have = false;
    bool go = true;
    auto flush = [&]() {
        if (have && go) go = cb(cur);
        cur = IRCode();
        have = false;
    };
    while (go && f.available()) {
        String line = f.readStringUntil('\n');
        line.trim();
        String val = line.substring(line.indexOf(':') + 1);
        val.trim();
        if (line.startsWith("name:")) {
            flush();
            cur.name = val;
            have = true;
        } else if (line.startsWith("type:")) cur.type = val;
        else if (line.startsWith("protocol:")) cur.protocol = val;
        else if (line.startsWith("address:")) cur.address = val;
        else if (line.startsWith("command:")) cur.command = val;
        else if (line.startsWith("frequency:")) cur.frequency = val.toInt();
        else if (line.startsWith("bits:")) cur.bits = val.toInt();
        else if (line.startsWith("data:") || line.startsWith("value:") || line.startsWith("state:")) cur.data = val;
        else if (line.startsWith("#")) flush();
    }
    flush();
    f.close();
}

// Sends every signal called `cmd` from the file, with progress. Returns true if finished (not aborted).
bool sendAllMatching(FS &fs, const String &path, const String &category, const String &cmd, int total) {
    int sent = 0;
    bool aborted = false;
    drawMainBorder();
    riftDrawRemoteProgress(category, friendly(cmd), 0, total, true);
    forEachSignal(fs, path, [&](IRCode &code) {
        if (!code.name.equalsIgnoreCase(cmd)) return true;
        sendIRCommand(&code, true);
        sent++;
        riftDrawRemoteProgress(category, friendly(cmd), sent, total, false);
        // wait between devices, but react to the back button
        unsigned long t = millis();
        while (millis() - t < 150) {
            if (check(EscPress)) {
                aborted = true;
                return false;
            }
            delay(5);
        }
        return true;
    });
    return !aborted;
}

void commandMenu(FS &fs, const Category &cat, const String &path) {
    displayTextLine("Reading " + String(cat.label) + "...");
    std::vector<CmdCount> cmds;
    forEachSignal(fs, path, [&](IRCode &code) {
        if (code.name == "") return true;
        for (auto &c : cmds) {
            if (c.name.equalsIgnoreCase(code.name)) {
                c.count++;
                return true;
            }
        }
        if (cmds.size() < 40) cmds.push_back({code.name, 1});
        return true;
    });
    if (cmds.empty()) {
        displayError("No commands found", true);
        return;
    }

    int selected = 0;
    while (true) {
        bool back = false;
        options = {};
        for (auto &c : cmds) {
            String name = c.name;
            int total = c.count;
            options.push_back({friendly(c.name), [=, &fs]() {
                                   bool done = sendAllMatching(fs, path, String(cat.label), name, total);
                                   displayTextLine(done ? "Done" : "Stopped");
                                   delay(600);
                               }});
        }
        options.push_back({"Back", [&]() { back = true; }});
        // Overview grid: see every command of this category on screen at once.
        selected = loopOptions(options, MENU_TYPE_SUBMENU_GRID, cat.label, selected);
        if (back || selected < 0) return;
    }
}

} // namespace

void riftUniversalRemotes() {
    FS *fs = databaseFs();
    if (!fs) {
        displayError("IR databases missing. Flash the full Rift .bin", true);
        return;
    }
    checkIrTxPin();

    // Offer only the categories whose database is present.
    std::vector<const Category *> found;
    for (const auto &c : kCategories) {
        if (fs->exists(String(RIFT_UNIVERSAL_DIR) + "/" + c.file)) found.push_back(&c);
    }
    if (found.empty()) {
        displayError("No IR databases found", true);
        return;
    }

    const int n = (int)found.size();
    int selected = 0;
    while (true) {
        bool back = false;
        options = {};
        for (auto c : found) {
            options.push_back({c->label, [=]() {
                                   commandMenu(*fs, *c, String(RIFT_UNIVERSAL_DIR) + "/" + c->file);
                               }});
        }
        options.push_back({"Back", [&]() { back = true; }});
        // Overview grid: see every category on screen at once.
        selected = loopOptions(options, MENU_TYPE_SUBMENU_GRID, "Universal Remotes", selected);
        if (back || selected < 0 || selected >= n) return; // `options` is reused by the nested menus
    }
}
