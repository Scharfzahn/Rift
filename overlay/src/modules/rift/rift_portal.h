// Rift - rotating portal renderer (hardware independent).
//
// Renders the Rift boot portal into an RGB565 framebuffer. The renderer only
// does integer table lookups per pixel, so it runs comfortably on an ESP32-S3
// and can also be compiled on a PC (see Rift/tools/portal_preview.cpp).
#pragma once
#include <stdint.h>

class RiftPortal {
public:
    // Total length of the boot animation in milliseconds.
    static constexpr uint32_t kTotalMs = 4600;

    ~RiftPortal() { end(); }

    // Allocates the lookup tables for a w x h screen. Returns false when out of memory.
    bool begin(int w, int h);
    void end();

    // open:      256 = normal size, <256 the portal is still opening, >256 the camera flies in
    // fade:      0..255 global brightness
    // textAlpha: 0..255 opacity of the "Rift" lettering
    void render(uint16_t *fb, uint32_t t_ms, int open, int fade, int textAlpha);

    // Fills open / fade / textAlpha for the given time of the boot animation.
    static void timeline(uint32_t t_ms, int &open, int &fade, int &textAlpha);

    // Recolours the portal from the user's chosen primary/secondary/background colour (RGB565):
    // inner edge == primary, outer edge/core == secondary, "RIFT" lettering tinted towards primary,
    // void/background == bg. Safe to call every frame; a no-op once the same colours are already
    // applied. Defaults to Rift's own cyan/violet/black if never called.
    void setColors(uint16_t pri565, uint16_t sec565, uint16_t bg565);

    // Convenience: timeline() + render().
    void renderAt(uint16_t *fb, uint32_t t_ms) {
        int open, fade, text;
        timeline(t_ms, open, fade, text);
        render(fb, t_ms, open, fade, text);
    }

private:
    static constexpr int kBands = 8; // 0..6 swirl colour bands (inner -> outer), 7 = core
    static constexpr int kStars = 36;
    static constexpr int kTxtW = 64;
    static constexpr int kTxtH = 28;

    int w_ = 0, h_ = 0, cx_ = 0, cy_ = 0;
    uint8_t *dq_ = nullptr; // distance from the centre, 0..255
    uint8_t *aq_ = nullptr; // angle around the centre, 0..255

    uint8_t remap_[256];
    uint8_t twist1_[256], twist2_[256];
    uint8_t env_[256], floor_[256], band_[256];
    uint8_t wave_[256];
    uint16_t pal_[kBands * 256];
    int lastFade_ = -1;
    int lastColorKey_ = -1; // forces a palette rebuild after setColors() changes the colours
    // Rift's own default cyan/violet/black (see rift_theme.h's RIFT_CYAN/RIFT_VIOLET), as plain
    // 0..255 RGB. The void colour starts slightly above black so the swirl still reads against it.
    float priR_ = 70, priG_ = 224, priB_ = 255;
    float secR_ = 155, secG_ = 77, secB_ = 255;
    float bgR_ = 3, bgG_ = 0, bgB_ = 14;

    struct Star {
        int16_t x, y;
        uint8_t phase, speed;
    } stars_[kStars];

    uint8_t txtCov_[kTxtW * kTxtH];  // letter coverage
    uint8_t txtGlow_[kTxtW * kTxtH]; // soft halo around the letters
    int txtX_ = 0, txtY_ = 0;

    void buildTables();
    void buildPalette(int fade);
    void buildText(float scale);
    void drawStars(uint16_t *fb, uint32_t t_ms, int open, int fade);
    void drawText(uint16_t *fb, uint32_t t_ms, int alpha, int fade);
};
