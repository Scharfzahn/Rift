// Rift - Casino: a 3-reel fruit machine with pixel-art symbols and smoothly rolling reels.
// The reels, lights and coins are composed in an off-screen buffer and pushed in one go (no flicker).
#pragma once
#include <Arduino.h>
#include <stdint.h>

void riftCasino();

class RiftCasino {
public:
    ~RiftCasino() { free(fb_); }

    bool begin();      // allocates the reel buffer for the current screen size
    void drawScreen(); // full redraw
    void changeBet();
    bool spin(uint32_t now); // false: not enough credits
    bool spinning() const { return spinning_; }
    void update(uint32_t now); // advances the animation and redraws what changed

private:
    static constexpr int kReels = 3;

    uint16_t *fb_ = nullptr;
    int bw_ = 0, bh_ = 0, by_ = 0; // reel band: size and position on screen
    int reelW_ = 0, reelH_ = 0, reelGap_ = 0, scale_ = 2;

    long balance_ = 1000, shown_ = 1000; // shown_ counts towards balance_
    int bet_ = 1;
    float pos_[kReels] = {0, 6, 12}; // strip position in symbols; whole number = symbol centred
    float from_[kReels] = {}, to_[kReels] = {};
    uint32_t start_ = 0, dur_[kReels] = {}, resultAt_ = 0;
    bool spinning_ = false, landed_[kReels] = {};
    bool teaser_ = false; // first two reels match: the third one takes its time
    int win_ = 0;         // multiplier of the last spin
    uint32_t wins_ = 0;   // reel mask of the winning symbols
    String message_ = "Good luck!";
    uint16_t color_ = 0;

    int symbolAt(int index) const;
    void evaluate(uint32_t now);
    void render(uint32_t now);
    void drawReel(int reel, int x, int y, uint32_t now);
    void drawSprite(int sym, int cx, int cy, int scale, int top, int bottom, int shade, int smear);
    void drawCoins(uint32_t age, int count);
    void put(int x, int y, uint16_t c);
    void drawHeader();
    void drawMessage();
    void drawBet();
};
