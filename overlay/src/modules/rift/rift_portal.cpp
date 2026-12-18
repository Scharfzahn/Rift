// Rift - rotating portal renderer (hardware independent). See rift_portal.h.
#include "rift_portal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#if defined(ARDUINO)
#include <Arduino.h>
#include <esp_heap_caps.h>
// Prefer PSRAM (the lookup tables are streamed sequentially, so this is fast enough and keeps the
// internal RAM free for Wi-Fi/BLE); fall back to internal RAM.
static void *riftAlloc(size_t n) {
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) p = heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p;
}
#else
static void *riftAlloc(size_t n) { return malloc(n); }
#endif

namespace {

constexpr float kPi = 3.14159265f;

struct Rgb {
    float r, g, b;
};
struct Stop {
    int at;
    Rgb c;
};

inline float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
inline float smoothstep(float a, float b, float x) {
    float t = clamp01((x - a) / (b - a));
    return t * t * (3 - 2 * t);
}
inline uint16_t pack565(float r, float g, float b) {
    int R = (int)(r + 0.5f), G = (int)(g + 0.5f), B = (int)(b + 0.5f);
    if (R > 255) R = 255;
    if (G > 255) G = 255;
    if (B > 255) B = 255;
    if (R < 0) R = 0;
    if (G < 0) G = 0;
    if (B < 0) B = 0;
    return (uint16_t)(((R & 0xF8) << 8) | ((G & 0xFC) << 3) | (B >> 3));
}
inline void unpack565(uint16_t c, int &r, int &g, int &b) {
    r = (c >> 8) & 0xF8;
    g = (c >> 3) & 0xFC;
    b = (c << 3) & 0xF8;
}

// Gradient lookup between stops (sorted by `at`).
Rgb gradient(const Stop *s, int n, int v) {
    if (v <= s[0].at) return s[0].c;
    for (int i = 1; i < n; i++) {
        if (v <= s[i].at) {
            float t = (float)(v - s[i - 1].at) / (float)(s[i].at - s[i - 1].at);
            return {
                s[i - 1].c.r + (s[i].c.r - s[i - 1].c.r) * t,
                s[i - 1].c.g + (s[i].c.g - s[i - 1].c.g) * t,
                s[i - 1].c.b + (s[i].c.b - s[i - 1].c.b) * t
            };
        }
    }
    return s[n - 1].c;
}

inline Rgb mix(Rgb a, Rgb b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

constexpr Rgb kVoid = {3, 0, 14}; // same near-black start for every gradient, regardless of hue
constexpr Rgb kWhite = {255, 255, 255};

// "RIFT" lettering as stroked line segments (letter-local coordinates, y = 0..15).
struct Seg {
    float x0, y0, x1, y1;
};
struct Letter {
    float xOff;
    int n;
    Seg s[6];
};
const Letter kLetters[] = {
    // R
    {0, 6, {{0, 15, 0, 0}, {0, 0, 7, 0}, {7, 0, 9.5f, 2}, {9.5f, 2, 9.5f, 5.5f}, {9.5f, 5.5f, 7, 7.5f}, {0, 7.5f, 7, 7.5f}}},
    // I (the leg of R is added below)
    {15, 1, {{0, 0, 0, 15}}},
    // F
    {20, 3, {{0, 0, 0, 15}, {0, 0, 9, 0}, {0, 7.2f, 7, 7.2f}}},
    // T
    {34, 2, {{5, 0, 5, 15}, {0, 0, 10, 0}}},
};
const Seg kRLeg = {4.5f, 7.5f, 9.5f, 15};

float distToSeg(float px, float py, const Seg &s) {
    float vx = s.x1 - s.x0, vy = s.y1 - s.y0;
    float wx = px - s.x0, wy = py - s.y0;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 0 ? (wx * vx + wy * vy) / len2 : 0;
    t = clamp01(t);
    float dx = px - (s.x0 + vx * t), dy = py - (s.y0 + vy * t);
    return sqrtf(dx * dx + dy * dy);
}

} // namespace

bool RiftPortal::begin(int w, int h) {
    end();
    w_ = w;
    h_ = h;
    cx_ = w / 2;
    cy_ = h / 2;
    size_t n = (size_t)w * h;
    dq_ = (uint8_t *)riftAlloc(n);
    aq_ = (uint8_t *)riftAlloc(n);
    if (!dq_ || !aq_) {
        end();
        return false;
    }
    const float maxD = 0.5f * sqrtf((float)w * w + (float)h * h);
    const float dqScale = 255.0f / maxD;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float dx = x + 0.5f - w / 2.0f, dy = y + 0.5f - h / 2.0f;
            float d = sqrtf(dx * dx + dy * dy) * dqScale;
            float a = atan2f(dy, dx) / (2 * kPi); // -0.5 .. 0.5
            if (a < 0) a += 1.0f;
            int di = (int)(d + 0.5f), ai = (int)(a * 256.0f) & 255;
            dq_[y * w + x] = di > 255 ? 255 : di;
            aq_[y * w + x] = ai;
        }
    }
    buildTables();
    buildText(1.0f);
    lastFade_ = -1;
    return true;
}

void RiftPortal::end() {
    free(dq_);
    free(aq_);
    dq_ = aq_ = nullptr;
}

void RiftPortal::buildTables() {
    const float S = (w_ < h_ ? w_ : h_) / 135.0f; // everything below is designed for 135 px height
    const float maxD = 0.5f * sqrtf((float)w_ * w_ + (float)h_ * h_);
    const float dqScale = 255.0f / maxD;
    const float Rc = 30 * S, Rout = 62 * S;

    for (int i = 0; i < 256; i++) {
        float r = 0.5f - 0.5f * cosf(2 * kPi * i / 256.0f); // 0..1
        wave_[i] = (uint8_t)(powf(0.5f + 0.5f * cosf(2 * kPi * i / 256.0f), 2.4f) * 255.0f + 0.5f);
        (void)r;
    }

    for (int d = 0; d < 256; d++) {
        float p = d / dqScale; // distance in pixels

        // brightness envelope of the swirl
        float env = smoothstep(Rc, Rc + 7 * S, p);
        if (p > Rout) env *= expf(-(p - Rout) / (7.0f * S)) * 0.55f;
        env_[d] = (uint8_t)(env * 255.0f + 0.5f);

        // minimum brightness: dark core, glowing event horizon, thin outer ring
        float fl = 0;
        if (p < Rc) {
            float k = p / Rc;
            fl = 6 + k * k * k * 55 + 110 * expf(-(Rc - p) / (3.0f * S));
        }
        float hz = (p - Rc - 0.5f * S) / (1.4f * S);
        fl = fmaxf(fl, 255.0f * expf(-hz * hz));
        float ro = (p - Rout) / (1.1f * S);
        fl = fmaxf(fl, 200.0f * expf(-ro * ro));
        floor_[d] = (uint8_t)(fl > 255 ? 255 : fl);

        // colour band: 0..6 inner->outer swirl, 7 core
        if (p < Rc) band_[d] = 7;
        else {
            float k = (p - Rc) / (Rout + 8 * S - Rc);
            int b = (int)(clamp01(k) * 6.99f);
            band_[d] = (uint8_t)b;
        }

        // spiral winding (units: 256 = one arm period)
        float tw1 = p > Rc ? 190.0f * logf(1.0f + (p - Rc) / (6.0f * S)) : 0;
        float tw2 = p > Rc ? 6.0f * (p - Rc) / S : 0;
        twist1_[d] = (uint8_t)((int)tw1 & 255);
        twist2_[d] = (uint8_t)((int)tw2 & 255);
    }

    // stars: scattered outside the portal
    uint32_t rng = 0xC0FFEE11u;
    auto next = [&rng]() {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return rng;
    };
    for (int i = 0; i < kStars; i++) {
        for (int tries = 0; tries < 40; tries++) {
            int x = (int)(next() % (uint32_t)w_), y = (int)(next() % (uint32_t)h_);
            float dx = x - w_ / 2.0f, dy = y - h_ / 2.0f;
            if (sqrtf(dx * dx + dy * dy) > Rout + 12 * S || tries == 39) {
                stars_[i] = {(int16_t)x, (int16_t)y, (uint8_t)next(), (uint8_t)(2 + next() % 5)};
                break;
            }
        }
    }
}

namespace {
inline void unpack565f(uint16_t c, float &r, float &g, float &b) {
    r = ((c >> 11) & 0x1F) * (255.0f / 31.0f);
    g = ((c >> 5) & 0x3F) * (255.0f / 63.0f);
    b = (c & 0x1F) * (255.0f / 31.0f);
}
} // namespace

void RiftPortal::setColors(uint16_t pri565, uint16_t sec565, uint16_t bg565) {
    int key = ((int)pri565 << 16) ^ ((int)sec565 << 5) ^ bg565;
    if (key == lastColorKey_) return;
    lastColorKey_ = key;
    lastFade_ = -1; // force buildPalette() to recompute on the next render
    unpack565f(pri565, priR_, priG_, priB_);
    unpack565f(sec565, secR_, secG_, secB_);
    unpack565f(bg565, bgR_, bgG_, bgB_);
    // Background is usually black (0x0000); keep the void at least a little above pure black so the
    // swirl still reads against it. A custom background still tints it, just not at full brightness.
    bgR_ = fmaxf(bgR_, 3.0f) * 0.55f + 1.0f;
    bgG_ = bgG_ * 0.55f;
    bgB_ = fmaxf(bgB_, 14.0f) * 0.55f + 1.0f;
}

void RiftPortal::buildPalette(int fade) {
    if (fade == lastFade_) return;
    lastFade_ = fade;
    const float f = fade / 255.0f;

    const Rgb pri = {priR_, priG_, priB_}, sec = {secR_, secG_, secB_}, voidC = {bgR_, bgG_, bgB_};
    // Inner edge of the portal (primary colour, hot/white core) -> outer edge (secondary colour).
    // Stop positions (70/150, 90/170) are unchanged from the original hand-tuned cyan/violet design;
    // only the actual colours now follow whatever the user picked in Setup -> Colors.
    const Stop inner[] = {
        {0,   voidC                   },
        {70,  mix(voidC, pri, 0.62f)  },
        {150, pri                     },
        {255, mix(pri, kWhite, 0.62f) },
    };
    const Stop outer[] = {
        {0,   voidC                   },
        {90,  mix(voidC, sec, 0.55f)  },
        {170, sec                     },
        {255, mix(sec, kWhite, 0.42f) },
    };
    const Stop core[] = {
        {0,   mix(voidC, Rgb{0, 0, 0}, 0.3f)},
        {60,  mix(voidC, sec, 0.30f)        },
        {255, mix(voidC, sec, 0.62f)        },
    };

    for (int b = 0; b < kBands; b++) {
        for (int v = 0; v < 256; v++) {
            Rgb c;
            if (b == 7) {
                c = gradient(core, 3, v);
            } else {
                float t = b / 6.0f;
                Rgb a = gradient(inner, 4, v), o = gradient(outer, 4, v);
                c = mix(a, o, t);
            }
            pal_[b * 256 + v] = pack565(c.r * f, c.g * f, c.b * f);
        }
    }
}

void RiftPortal::buildText(float scale) {
    (void)scale;
    const float shear = 0.14f, stroke = 1.8f;
    const float ox = 9.0f, oy = 6.5f;
    txtX_ = cx_ - kTxtW / 2;
    txtY_ = cy_ - kTxtH / 2;

    auto shearX = [&](float x, float y) { return x + (15.0f - y) * shear; };
    for (int py = 0; py < kTxtH; py++) {
        for (int px = 0; px < kTxtW; px++) {
            float x = px + 0.5f - ox, y = py + 0.5f - oy;
            float best = 1e9f;
            for (int li = 0; li < 4; li++) {
                const Letter &L = kLetters[li];
                for (int si = 0; si < L.n; si++) {
                    Seg s = L.s[si];
                    s.x0 = shearX(s.x0 + L.xOff, s.y0);
                    s.x1 = shearX(s.x1 + L.xOff, s.y1);
                    best = fminf(best, distToSeg(x, y, s));
                }
            }
            Seg leg = kRLeg;
            leg.x0 = shearX(leg.x0, leg.y0);
            leg.x1 = shearX(leg.x1, leg.y1);
            best = fminf(best, distToSeg(x, y, leg));

            float cov = clamp01(stroke + 0.5f - best);
            float glow = clamp01(1.0f - (best - stroke) / 5.0f);
            txtCov_[py * kTxtW + px] = (uint8_t)(cov * 255.0f + 0.5f);
            txtGlow_[py * kTxtW + px] = (uint8_t)(glow * glow * 255.0f + 0.5f);
        }
    }
}

void RiftPortal::timeline(uint32_t t, int &open, int &fade, int &textAlpha) {
    auto easeOut = [](float x) { return 1 - (1 - x) * (1 - x) * (1 - x); };
    fade = 255;
    textAlpha = 0;
    if (t < 900) {
        open = 14 + (int)(easeOut(t / 900.0f) * (256 - 14));
    } else if (t < 3700) {
        float breath = sinf((t - 900) / 380.0f) * 5.0f;
        open = 256 + (int)breath;
        float k = clamp01((t - 1000) / 400.0f);
        textAlpha = (int)(k * 255);
    } else {
        float u = clamp01((t - 3700) / (float)(kTotalMs - 3700));
        open = 256 + (int)(u * u * 620.0f);
        textAlpha = (int)(255.0f * (1.0f - clamp01(u * 3.0f)));
        fade = (int)(255.0f * (1.0f - smoothstep(0.55f, 1.0f, u)));
    }
}

void RiftPortal::render(uint16_t *fb, uint32_t t_ms, int open, int fade, int textAlpha) {
    if (!dq_ || !fb) return;
    if (open < 1) open = 1;
    if (fade < 0) fade = 0;
    if (fade > 255) fade = 255;
    buildPalette(fade);

    for (int i = 0; i < 256; i++) {
        int d = (i * 256) / open;
        remap_[i] = d > 255 ? 255 : d;
    }

    // spin speed rises while the camera flies into the portal
    float zoomBoost = open > 256 ? (open - 256) / 620.0f : 0;
    uint32_t phase = (uint32_t)(t_ms * 0.30f + zoomBoost * zoomBoost * 420.0f);
    const uint8_t t1 = (uint8_t)(phase & 255);
    const uint8_t t2 = (uint8_t)((uint32_t)(-(int32_t)(t_ms * 0.18f)) & 255);
    const int pulse = 238 + (int)(17.0f * sinf(t_ms / 260.0f)); // 221..255

    const size_t n = (size_t)w_ * h_;
    const uint8_t *dq = dq_, *aq = aq_;
    for (size_t i = 0; i < n; i++) {
        const uint8_t d = remap_[dq[i]];
        const uint8_t a = aq[i];
        const uint8_t ph1 = (uint8_t)(a * 3 + twist1_[d] + t1);
        const uint8_t ph2 = (uint8_t)(a * 5 - twist2_[d] + t2);
        uint32_t v1 = wave_[ph1];
        uint32_t v2 = wave_[ph2] >> 1;
        uint32_t v = v1 + v2 - ((v1 * v2) >> 8);
        v = (v * env_[d] * pulse) >> 16;
        if (v > 255) v = 255;
        if (floor_[d] > v) v = floor_[d];
        fb[i] = pal_[band_[d] * 256 + v];
    }

    drawStars(fb, t_ms, open, fade);
    if (textAlpha > 0) drawText(fb, t_ms, textAlpha, fade);
}

void RiftPortal::drawStars(uint16_t *fb, uint32_t t_ms, int open, int fade) {
    if (open > 300) return;
    for (int i = 0; i < kStars; i++) {
        const Star &s = stars_[i];
        int tw = (int)(127.0f + 127.0f * sinf(t_ms * s.speed / 900.0f + s.phase));
        int br = (tw * fade) / 255;
        if (br < 24) continue;
        uint16_t old = fb[s.y * w_ + s.x];
        int r, g, b;
        unpack565(old, r, g, b);
        r = r + ((255 - r) * br >> 9);
        g = g + ((255 - g) * br >> 9);
        b = b + ((255 - b) * br >> 8);
        fb[s.y * w_ + s.x] = pack565((float)r, (float)g, (float)b);
    }
}

void RiftPortal::drawText(uint16_t *fb, uint32_t t_ms, int alpha, int fade) {
    const int glowPulse = 150 + (int)(60.0f * sinf(t_ms / 330.0f)); // 90..210
    // "RIFT" itself tints towards the primary colour (mostly white, so it stays legible) instead of
    // always being flat white, so the lettering also follows whatever colour the user picked.
    const int letR = (int)(255 * 0.7f + priR_ * 0.3f);
    const int letG = (int)(255 * 0.7f + priG_ * 0.3f);
    const int letB = (int)(255 * 0.7f + priB_ * 0.3f);
    for (int py = 0; py < kTxtH; py++) {
        int y = txtY_ + py;
        if (y < 0 || y >= h_) continue;
        for (int px = 0; px < kTxtW; px++) {
            int x = txtX_ + px;
            if (x < 0 || x >= w_) continue;
            int cov = txtCov_[py * kTxtW + px];
            int glow = txtGlow_[py * kTxtW + px];
            if (!cov && !glow) continue;
            uint16_t *p = &fb[y * w_ + x];
            int r, g, b;
            unpack565(*p, r, g, b);
            // secondary-coloured halo (matches the outer ring / core)
            int ga = (glow * glowPulse >> 8) * alpha >> 9; // 0..~100
            r += (((int)secR_ - r) * ga) >> 8;
            g += (((int)secG_ - g) * ga) >> 8;
            b += (((int)secB_ - b) * ga) >> 8;
            // bright letters, tinted towards the primary colour
            int ca = cov * alpha >> 8;
            r += ((letR - r) * ca) >> 8;
            g += ((letG - g) * ca) >> 8;
            b += ((letB - b) * ca) >> 8;
            r = r * fade / 255;
            g = g * fade / 255;
            b = b * fade / 255;
            *p = pack565((float)r, (float)g, (float)b);
        }
    }
}
