#include "rift_bootgif.h"
#include <AnimatedGIF.h>
#include <LittleFS.h>
#include <SD.h>
#include <esp_partition.h>
#include <globals.h>

namespace {

constexpr size_t kMaxBytes = 512 * 1024 - 8; // the "bootgif" partition minus its header (see web/flash.js)

uint8_t *gData = nullptr;
size_t gSize = 0;
AnimatedGIF *gGif = nullptr;
uint16_t *gFrame = nullptr;
int gW = 0, gH = 0;                     // screen
int gCw = 0, gCh = 0;                   // GIF canvas
int gOw = 0, gOh = 0, gOx = 0, gOy = 0; // canvas as shown on screen

void *alloc(size_t n) {
    void *p = psramFound() ? ps_malloc(n) : nullptr;
    return p ? p : malloc(n);
}

bool loadFile(fs::FS &fs) {
    if (!fs.exists("/boot.gif")) return false;
    File f = fs.open("/boot.gif");
    size_t size = f ? f.size() : 0;
    if (size == 0 || size > kMaxBytes || !(gData = (uint8_t *)alloc(size))) return false;
    if (f.read(gData, size) != size) {
        free(gData);
        gData = nullptr;
        return false;
    }
    gSize = size;
    return true;
}

// Written by the web flasher: "RGIF", length (little endian), then the file.
bool loadPartition() {
    const esp_partition_t *part =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "bootgif");
    uint8_t head[8];
    if (!part || esp_partition_read(part, 0, head, sizeof(head)) != ESP_OK) return false;
    if (memcmp(head, "RGIF", 4) != 0) return false;
    uint32_t size;
    memcpy(&size, head + 4, 4);
    if (size == 0 || size > kMaxBytes || size + sizeof(head) > part->size) return false;
    if (!(gData = (uint8_t *)alloc(size))) return false;
    if (esp_partition_read(part, sizeof(head), gData, size) != ESP_OK) {
        free(gData);
        gData = nullptr;
        return false;
    }
    gSize = size;
    return true;
}

// One decoded line, scaled into gFrame (nearest neighbour).
void draw(GIFDRAW *d) {
    int sy = d->iY + d->y;
    if (sy >= gCh) return;
    int y0 = (sy * gOh + gCh - 1) / gCh, y1 = ((sy + 1) * gOh + gCh - 1) / gCh;
    int x0 = (d->iX * gOw + gCw - 1) / gCw, x1 = ((d->iX + d->iWidth) * gOw + gCw - 1) / gCw;
    if (x1 > gOw) x1 = gOw;
    for (int y = y0; y < y1 && y < gOh; y++) {
        uint16_t *row = gFrame + (size_t)(gOy + y) * gW + gOx;
        for (int x = x0; x < x1; x++) {
            uint8_t c = d->pPixels[x * gCw / gOw - d->iX];
            if (d->ucHasTransparency && c == d->ucTransparent) {
                if (d->ucDisposalMethod != 2) continue; // keep what is already there
                c = d->ucBackground;
            }
            row[x] = d->pPalette[c];
        }
    }
}

bool openGif() {
    gGif->begin(GIF_PALETTE_RGB565_LE);
    if (!gGif->open(gData, (int)gSize, draw)) return false;
    gCw = gGif->getCanvasWidth();
    gCh = gGif->getCanvasHeight();
    return gCw > 0 && gCh > 0;
}

} // namespace

bool riftGifLoad() {
    riftGifEnd();
    return (sdcardMounted && loadFile(SD)) || loadFile(LittleFS) || loadPartition();
}

bool riftGifBegin(int W, int H) {
    free(gFrame);
    gFrame = (uint16_t *)alloc((size_t)W * H * sizeof(uint16_t));
    if (!gData || !gFrame) return false;
    memset(gFrame, 0, (size_t)W * H * sizeof(uint16_t));
    if (!gGif) gGif = new AnimatedGIF(); // ~25 KB: keep it off the task stack
    else gGif->close();
    if (!openGif()) return false;

    gW = W;
    gH = H;
    gOw = gCw;
    gOh = gCh;
    if (gOw > W) {
        gOw = W;
        gOh = max(1, gCh * W / gCw);
    }
    if (gOh > H) {
        gOh = H;
        gOw = max(1, gCw * H / gCh);
    }
    gOx = (W - gOw) / 2;
    gOy = (H - gOh) / 2;
    return true;
}

const uint16_t *riftGifNext(int &delayMs, bool &last) {
    delayMs = 0;
    int result = gGif->playFrame(false, &delayMs, nullptr);
    if (result < 0) return nullptr;
    last = result == 0;
    if (last) gGif->reset();
    if (delayMs < 20) delayMs = 100; // same as browsers do for "no delay"
    return gFrame;
}

void riftGifEnd() {
    if (gGif) gGif->close();
    delete gGif;
    gGif = nullptr;
    free(gFrame);
    gFrame = nullptr;
    free(gData);
    gData = nullptr;
    gSize = 0;
}
