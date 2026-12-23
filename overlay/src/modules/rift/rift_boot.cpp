#include "rift_boot.h"
#include "rift_bootgif.h"
#include "rift_portal.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include <globals.h>

namespace {

SemaphoreHandle_t gMutex = nullptr;
volatile bool gStarted = false;
volatile bool gDone = true;
volatile bool gSkip = false;
volatile bool gRelayout = false;
volatile bool gReady = false;         // initialisation finished -> zoom into the portal
volatile uint32_t gReadyAt = 0;       // ms after animation start when gReady was set
volatile uint32_t gStartMs = 0;
bool gCustom = false;                 // a boot.gif replaces the portal
bool gHeld = false;                   // the mutex is held by riftBootLock()

constexpr uint32_t kHoldStart = 1300; // timeline: portal fully open, "RIFT" visible
constexpr uint32_t kZoomStart = 3700; // timeline: fly into the portal
constexpr uint32_t kHoldLen = kZoomStart - kHoldStart;
constexpr uint32_t kGifMin = 3000;    // custom GIF: short ones repeat until at least this long
constexpr uint32_t kGifMax = 10000;   // ... and long ones are cut off here

// Maps real time to animation time. While the firmware is still initialising the portal stays in its
// "hold" pose; once initialisation is done the zoom plays (never earlier than the normal timeline).
uint32_t animTime(uint32_t t) {
    if (t < kZoomStart) return t;
    if (!gReady) return kHoldStart + (t - kHoldStart) % kHoldLen;
    uint32_t zs = gReadyAt > kZoomStart ? gReadyAt : kZoomStart;
    if (t < zs) return kHoldStart + (t - kHoldStart) % kHoldLen;
    return kZoomStart + (t - zs);
}

// Plays the custom GIF: at least once through, and until initialisation is done. False: unreadable.
bool playGif() {
    int W = tft.width(), H = tft.height();
    bool shown = false;
    if (!riftGifBegin(W, H)) return false;
    while (!gSkip) {
        if (gRelayout) {
            gRelayout = false;
            W = tft.width();
            H = tft.height();
            if (!riftGifBegin(W, H)) break;
        }
        uint32_t frameStart = millis();
        int delayMs;
        bool last = false;
        const uint16_t *frame = riftGifNext(delayMs, last);
        if (!frame) break;
        xSemaphoreTake(gMutex, portMAX_DELAY);
        tft.pushImage(0, 0, W, H, (uint16_t *)frame);
        xSemaphoreGive(gMutex);
        shown = true;
        do { vTaskDelay(10 / portTICK_PERIOD_MS); } while (!gSkip && millis() - frameStart < (uint32_t)delayMs);

        uint32_t t = millis() - gStartMs;
        if (gReady && (t >= kGifMax || (last && t >= kGifMin))) break;
    }
    return shown;
}

void bootTask(void *) {
    if (gCustom) {
        bool shown = playGif();
        riftGifEnd();
        if (shown) {
            gDone = true;
            vTaskDelete(nullptr);
        }
    }
    // The portal object is ~10 KB: keep it off the task stack (a stack overflow here reboots the chip).
    RiftPortal *portal = new RiftPortal();
    uint16_t *fb = nullptr;
    int W = 0, H = 0;

    auto setup = [&]() -> bool {
        portal->end();
        free(fb);
        fb = nullptr;
        W = tft.width();
        H = tft.height();
        if (psramFound()) fb = (uint16_t *)ps_malloc((size_t)W * H * sizeof(uint16_t));
        if (!fb) fb = (uint16_t *)malloc((size_t)W * H * sizeof(uint16_t));
        return fb && portal->begin(W, H);
    };

    if (setup()) {
        while (!gSkip) {
            uint32_t t = millis() - gStartMs;
            uint32_t tl = animTime(t);
            if (tl >= RiftPortal::kTotalMs) break;
            if (gRelayout) {
                gRelayout = false;
                if (!setup()) break;
            }
            // bruceConfig is still at its defaults when this task starts (it loads from flash a
            // little later, in parallel); picking this up here means the portal switches to the
            // user's chosen colours as soon as they're available, with no extra synchronisation.
            portal->setColors(bruceConfig.priColor, bruceConfig.secColor, bruceConfig.bgColor);
            int open, fade, text;
            RiftPortal::timeline(tl, open, fade, text);
            portal->render(fb, t, open, fade, text);
            xSemaphoreTake(gMutex, portMAX_DELAY);
            tft.pushImage(0, 0, W, H, fb);
            xSemaphoreGive(gMutex);
            vTaskDelay(1);
        }
    }
    portal->end();
    delete portal;
    free(fb);
    gDone = true;
    vTaskDelete(nullptr);
}

} // namespace

void riftBootStart() {
    if (!gMutex) gMutex = xSemaphoreCreateMutex();
    tft.fillScreen(TFT_BLACK);
    tft.drawPixel(0, 0, 0); // forces communication with the TFT, avoids ghosting
    gSkip = gRelayout = gReady = false;
    gReadyAt = 0;
    gDone = false;
    gStartMs = millis();
    gStarted = true;
    gCustom = riftGifLoad();
    if (xTaskCreatePinnedToCore(bootTask, "RiftBoot", 10240, nullptr, 1, nullptr, 0) != pdPASS) {
        gDone = true; // no animation, boot continues normally
        gStarted = false;
        riftGifEnd();
    }
}

void riftBootLock() {
    if (gStarted && !gDone && gMutex) gHeld = xSemaphoreTake(gMutex, portMAX_DELAY) == pdTRUE;
}

void riftBootUnlock() {
    if (gHeld) {
        gHeld = false;
        xSemaphoreGive(gMutex);
    }
}

void riftBootRelayout() { gRelayout = true; }

void riftBootFinish() {
    if (!gStarted) return;
    gReadyAt = millis() - gStartMs;
    gReady = true;
    while (!gDone) {
        if (check(AnyKeyPress)) gSkip = true; // any key skips
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
    tft.fillScreen(bruceConfig.bgColor);
    delay(10);
}

void riftBootSkip() {
    if (!gStarted) return;
    gSkip = true;
    while (!gDone) vTaskDelay(5 / portTICK_PERIOD_MS);
    tft.fillScreen(bruceConfig.bgColor);
}
