// Rift - Casino. See rift_casino.h.
#include "rift_casino.h"
#include "rift_font.h"
#include "rift_theme.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include <globals.h>
#include <math.h>

namespace {

enum CasinoSym { SYM_CHERRY, SYM_LEMON, SYM_ORANGE, SYM_GRAPE, SYM_BELL, SYM_SEVEN };

// Frequency in this strip is the odds: cherries/lemons common, bells rare, 7 rarest (1 in 20).
const uint8_t kReelStrip[] = {
    SYM_CHERRY, SYM_LEMON, SYM_ORANGE, SYM_CHERRY, SYM_GRAPE, SYM_LEMON, SYM_BELL, SYM_ORANGE,
    SYM_CHERRY, SYM_LEMON, SYM_GRAPE,  SYM_ORANGE, SYM_CHERRY, SYM_LEMON, SYM_BELL, SYM_GRAPE,
    SYM_ORANGE, SYM_CHERRY, SYM_LEMON, SYM_SEVEN,
};
constexpr int kStripLen = sizeof(kReelStrip) / sizeof(kReelStrip[0]);
const int kBets[] = {10, 50, 100, 500};
const int kPayout[] = {4, 5, 8, 12, 25, 50}; // three of a kind
const char *const kNames[] = {"Cherry", "Lemon", "Orange", "Grape", "Bell", "7"};

// ---------------------------------------------------------------- pixel art (20 x 20)
// k outline, w white, r/R red/dark, y/Y yellow/dark, o/O orange/dark, p/P purple/dark,
// l light purple, g/G green/dark, b brown, q light yellow, . transparent
constexpr int kArt = 20;
const char *const kSprites[6][kArt] = {
    {// cherry
     "....................", "..............gggg..", "...........bbgggGg..", "..........b..gGGg...",
     ".........b.b..gg....", "........b...b.......", ".......b.....b......", "......b.......b.....",
     "...kkbkk......b.....", "..krrbrrk...kkbkk...", ".krwwrrrRk.krrbrrk..", ".krwrrrrRkkrwwrrrRk.",
     ".krrrrrrRkkrwrrrrRk.", ".krrrrrRRkkrrrrrrRk.", "..kRrRRRk.krrrrrRRk.", "...kkkkk...kRrRRRk..",
     "............kkkkk...", "....................", "....................", "...................."},
    {// lemon
     "....................", "....................", "............gg......", "..........ggGG......",
     ".......kkkkG........", ".....kkyyyykk.......", "....kyqqyyyyyk......", "...kyqwqyyyyyyk.....",
     "..kyqwqyyyyyyyyk....", ".kkyqqyyyyyyyyyykk..", "kyyyyyyyyyyyyyyyyyk.", ".kkyyyyyyyyyyyyYkk..",
     "..kyyyyyyyyyyyYYk...", "...kyyyyyyyyyYYk....", "....kYyyyyYYYYk.....", ".....kkYYYYYkk......",
     ".......kkkkk........", "....................", "....................", "...................."},
    {// orange
     "....................", "..........bgg.......", "..........bgGGg.....", ".......kkkbkGg......",
     ".....kkoooookk......", "....koooooooook.....", "...kooqqooooooOk....", "..kooqwqooooooOOk...",
     "..koqqqooooooooOk...", "..kooqooooOooooOk...", "..koooooooooooOOk...", "..koooOooooooOOOk...",
     "..kOoooooooOoOOOk...", "...kOooooooOOOOk....", "....kOOooOOOOOk.....", ".....kkOOOOOkk......",
     ".......kkkkk........", "....................", "....................", "...................."},
    {// grapes
     "..........b.........", ".........b..ggg.....", ".....gg.bb.gGGg.....", "....gGGgbgggGg......",
     "...kkk.kkkk.kkk.....", "..klppkklppkklppk...", "..kppPkkppPkkppPk...", "..kkPPkkkPPkkkPPk...",
     "...kkklppkklppkk....", "....kppPkkkppPk.....", "....kkPPk.kkPPk.....", ".....kkklppkkk......",
     ".......kppPk........", ".......kkPPk........", "........klpk........", "........kpPk........",
     ".........kk.........", "....................", "....................", "...................."},
    {// bell
     "....................", ".........kk.........", "........kyyk........", "......kkyyyykk......",
     ".....kyqqyyyyYk.....", "....kyqwqyyyyyYk....", "....kyqqyyyyyyYk....", "....kyqyyyyyyyYk....",
     "....kyqyyyyyyYYk....", "...kyqyyyyyyyyYYk...", "...kyyyyyyyyyyYYk...", "..kyyyyyyyyyyyyYYk..",
     ".kyqqqqqqqqqqqqqqyk.", ".kYYYYYYYYYYYYYYYYk.", "..kkkkkkbbbbkkkkkk..", "........bbbb........",
     ".........bb.........", "....................", "....................", "...................."},
    {// seven
     "....................", ".kkkkkkkkkkkkkkkkk..", ".kwwwwwwwwwwwwwwwk..", ".kwrrrrrrrrrrrrrrk..",
     ".kwrrrrrrrrrrrrrRk..", ".kwrrrRRRRRRrrrrRk..", ".kkkkkkkkkkkrrrRkk..", "..........kwrrRk....",
     ".........kwrrrRk....", "........kwrrrRk.....", "........kwrrRk......", ".......kwrrrRk......",
     ".......kwrrRk.......", "......kwrrrRk.......", "......kwrrrRk.......", "......kRRRRRk.......",
     "......kkkkkkk.......", "....................", "....................", "...................."},
};

struct ArtRgb {
    int r, g, b;
};
ArtRgb artColor(char c) {
    switch (c) {
        case 'k': return {40, 16, 24};
        case 'w': return {255, 255, 255};
        case 'r': return {232, 36, 52};
        case 'R': return {150, 14, 40};
        case 'y': return {255, 208, 40};
        case 'Y': return {204, 132, 10};
        case 'q': return {255, 244, 160};
        case 'o': return {255, 140, 24};
        case 'O': return {200, 82, 8};
        case 'p': return {150, 70, 200};
        case 'P': return {88, 34, 134};
        case 'l': return {214, 160, 255};
        case 'g': return {96, 200, 80};
        case 'G': return {36, 122, 56};
        default: return {140, 90, 44}; // b
    }
}

uint16_t shaded(ArtRgb c, int shade) { // shade 0..256
    return RIFT_RGB565(c.r * shade >> 8, c.g * shade >> 8, c.b * shade >> 8);
}

// Deceleration with a small overshoot, so a reel "clunks" into place.
float easeReel(float x) {
    const float s = 0.9f;
    x -= 1.0f;
    return 1.0f + x * x * ((s + 1.0f) * x + s);
}

} // namespace

bool RiftCasino::begin() {
    reelW_ = min(84, (tftWidth - 44) / 3);
    reelH_ = tftHeight * 44 / 100;
    reelGap_ = 8;
    scale_ = tftHeight >= 160 ? 3 : 2;
    bw_ = 3 * reelW_ + 2 * reelGap_ + 16;
    bh_ = reelH_ + 14;
    by_ = riftFontHeight(RF_SMALL) + 3;
    color_ = bruceConfig.secColor;
    free(fb_);
    fb_ = nullptr;
    const size_t bytes = (size_t)bw_ * bh_ * sizeof(uint16_t);
    if (psramFound()) fb_ = (uint16_t *)ps_malloc(bytes);
    if (!fb_) fb_ = (uint16_t *)malloc(bytes);
    return fb_ != nullptr;
}

int RiftCasino::symbolAt(int index) const {
    index %= kStripLen;
    return kReelStrip[index < 0 ? index + kStripLen : index];
}

void RiftCasino::put(int x, int y, uint16_t c) {
    if (x >= 0 && y >= 0 && x < bw_ && y < bh_) fb_[y * bw_ + x] = c;
}

// Sprite centred at cx/cy, clipped to rows [top, bottom). smear > 1 stretches it vertically (motion blur).
void RiftCasino::drawSprite(int sym, int cx, int cy, int scale, int top, int bottom, int shade, int smear) {
    const int size = kArt * scale;
    const int x0 = cx - size / 2, y0 = cy - size * smear / 2 + scale;
    for (int ay = 0; ay < kArt; ay++) {
        for (int ax = 0; ax < kArt; ax++) {
            const char c = kSprites[sym][ay][ax];
            if (c == '.') continue;
            const ArtRgb rgb = artColor(c);
            for (int dy = 0; dy < scale * smear; dy++) {
                const int y = y0 + ay * scale * smear + dy;
                if (y < top || y >= bottom) continue;
                if (smear > 1 && (y & 1)) continue; // every other row: reads as speed
                for (int dx = 0; dx < scale; dx++) put(x0 + ax * scale + dx, y, shaded(rgb, shade));
            }
        }
    }
}

void RiftCasino::drawReel(int reel, int x, int y, uint32_t now) {
    const bool rolling = spinning_ && !landed_[reel];
    const bool won = !spinning_ && (wins_ & (1u << reel));
    const bool blink = ((now - resultAt_) / 160) % 2 == 0;

    // drum: bright in the middle, falling off towards top and bottom
    for (int row = 0; row < reelH_; row++) {
        const int d = abs(2 * row - reelH_ + 1) * 256 / reelH_;
        const int light = 256 - d * d / 300;
        const uint16_t c = shaded({238, 232, 224}, light);
        for (int col = 0; col < reelW_; col++) put(x + col, y + row, c);
    }

    const float blurSpeed = rolling ? (to_[reel] - pos_[reel]) : 0;
    const int smear = blurSpeed > 4.0f ? 2 : 1;
    const int cell = kArt * scale_ + 4;
    const int centre = y + reelH_ / 2;
    const int base = (int)floorf(pos_[reel]);
    for (int k = base - 1; k <= base + 2; k++) {
        const int cy = centre + (int)lroundf((pos_[reel] - k) * cell);
        const int off = abs(cy - centre);
        const int shade = max(110, 256 - off * 150 / max(1, reelH_ / 2));
        const int pulse = won && off < 2 && blink ? 1 : 0;
        drawSprite(symbolAt(k), x + reelW_ / 2, cy - pulse, scale_, y, y + reelH_, shade, smear);
    }

    // frame
    uint16_t frame = bruceConfig.secColor;
    if (landed_[reel] || !spinning_) frame = bruceConfig.priColor;
    if (spinning_ && teaser_ && reel == 2 && !landed_[2]) frame = (now / 110) % 2 ? RIFT_AMBER : TFT_WHITE;
    if (won) frame = blink ? (uint16_t)RIFT_RGB565(255, 214, 70) : (uint16_t)TFT_WHITE;
    for (int t = 0; t < 2; t++) {
        for (int col = 1; col < reelW_ - 1; col++) {
            put(x + col, y - 1 - t, frame);
            put(x + col, y + reelH_ + t, frame);
        }
        for (int row = -1; row <= reelH_; row++) {
            put(x - 1 - t, y + row, frame);
            put(x + reelW_ + t, y + row, frame);
        }
    }
}

// Spinning coins raining over the reels. Stateless: position follows from the coin's number and age.
void RiftCasino::drawCoins(uint32_t age, int count) {
    for (int i = 0; i < count; i++) {
        const uint32_t h = (uint32_t)(i + 1) * 2654435761u;
        const int delayMs = (int)((h >> 8) % 700);
        const int t = (int)age - delayMs;
        if (t < 0) continue;
        const int y = -6 + t * (50 + (int)((h >> 3) % 40)) / 1000 + t * t / 18000;
        if (y > bh_ + 6) continue;
        const int x = (int)(h % (uint32_t)bw_);
        const int r = 4;
        const int w = (int)lroundf(fabsf(cosf(t / 90.0f + i)) * r); // flipping coin
        for (int dy = -r; dy <= r; dy++) {
            const int half = w * (int)lroundf(sqrtf((float)(r * r - dy * dy))) / r;
            for (int dx = -half; dx <= half; dx++) {
                const bool edge = dx == -half || dx == half || abs(dy) == r;
                put(x + dx, y + dy, edge ? RIFT_RGB565(170, 110, 10) : RIFT_RGB565(255, 206, 60));
            }
        }
        put(x, y - 1, TFT_WHITE);
    }
}

void RiftCasino::render(uint32_t now) {
    if (!fb_) return;
    for (int i = 0; i < bw_ * bh_; i++) fb_[i] = bruceConfig.bgColor;

    const int left = (bw_ - 3 * reelW_ - 2 * reelGap_) / 2, top = (bh_ - reelH_) / 2;
    for (int r = 0; r < kReels; r++) drawReel(r, left + r * (reelW_ + reelGap_), top, now);

    // marquee lights above and below, chasing; faster while spinning or after a win
    const int step = (int)(now / (spinning_ ? 70 : (win_ ? 110 : 320)));
    for (int i = 0, x = 4; x < bw_ - 2; i++, x += 9) {
        const bool on = (i + step) % 3 == 0;
        const uint16_t c = on ? (win_ == 50 ? ((i + step / 2) % 2 ? RIFT_AMBER : RIFT_RED) : bruceConfig.priColor)
                              : riftDim();
        for (int y : {1, bh_ - 3}) {
            put(x, y, c);
            put(x + 1, y, c);
            put(x, y + 1, c);
            put(x + 1, y + 1, c);
        }
    }

    if (win_ && !spinning_) drawCoins(now - resultAt_, win_ == 50 ? 60 : min(36, 8 + win_));
    tft.pushImage((tftWidth - bw_) / 2, by_, bw_, bh_, fb_);
}

void RiftCasino::drawHeader() {
    const int h = riftFontHeight(RF_SMALL);
    tft.fillRect(0, 0, tftWidth, h + 2, bruceConfig.bgColor);
    riftText("CASINO", 6, 2, RA_LEFT, RF_SMALL, bruceConfig.priColor, bruceConfig.bgColor);
    riftText(
        String((int)shown_) + " cr", tftWidth - 6, 2, RA_RIGHT, RF_SMALL, RIFT_RGB565(255, 206, 80),
        bruceConfig.bgColor
    );
}

void RiftCasino::drawMessage() {
    const int y = by_ + bh_ + 2;
    tft.fillRect(0, y, tftWidth, riftFontHeight(RF_BODY), bruceConfig.bgColor);
    riftText(message_, tftWidth / 2, y, RA_CENTER, RF_BODY, color_, bruceConfig.bgColor);
}

void RiftCasino::drawBet() {
    const int h = riftFontHeight(RF_SMALL);
    const int y = tftHeight - 2 * h - 3;
    tft.fillRect(0, y, tftWidth, h, bruceConfig.bgColor);
    riftText(
        "< BET " + String(kBets[bet_]) + " >", tftWidth / 2, y, RA_CENTER, RF_SMALL, bruceConfig.secColor,
        bruceConfig.bgColor
    );
}

void RiftCasino::drawScreen() {
    tft.fillScreen(bruceConfig.bgColor);
    drawHeader();
    render(resultAt_);
    drawMessage();
    drawBet();
    riftText(
        RIFT_HINT_CASINO, tftWidth / 2, tftHeight - riftFontHeight(RF_SMALL) - 1, RA_CENTER, RF_SMALL, riftDim(),
        bruceConfig.bgColor
    );
}

void RiftCasino::changeBet() {
    bet_ = (bet_ + 1) % (int)(sizeof(kBets) / sizeof(kBets[0]));
    drawBet();
}

bool RiftCasino::spin(uint32_t now) {
    if (kBets[bet_] > balance_) {
        message_ = "Not enough credits!";
        color_ = RIFT_RED;
        drawMessage();
        return false;
    }
    balance_ -= kBets[bet_];
    shown_ = balance_;
    int stop[kReels];
    for (int r = 0; r < kReels; r++) stop[r] = (int)random(kStripLen);
    teaser_ = symbolAt(stop[0]) == symbolAt(stop[1]);
    for (int r = 0; r < kReels; r++) {
        from_[r] = pos_[r];
        // at least one full turn, more for the later reels, ending exactly on the stop
        const int current = (int)lroundf(pos_[r]);
        const int ahead = (stop[r] - current % kStripLen + kStripLen) % kStripLen;
        const int extra = r == 2 && teaser_ ? 2 : 0;
        to_[r] = (float)(current + ahead + kStripLen * (1 + r / 2 + extra));
        dur_[r] = 1100 + 450 * r + (r == 2 && teaser_ ? 1200 : 0);
        landed_[r] = false;
    }
    start_ = now;
    spinning_ = true;
    win_ = 0;
    wins_ = 0;
    message_ = "";
    drawHeader();
    drawMessage();
    return true;
}

void RiftCasino::evaluate(uint32_t now) {
    int s[kReels];
    for (int r = 0; r < kReels; r++) s[r] = symbolAt((int)lroundf(pos_[r]));
    const long bet = kBets[bet_];
    const int sevens = (s[0] == SYM_SEVEN) + (s[1] == SYM_SEVEN) + (s[2] == SYM_SEVEN);
    resultAt_ = now;
    message_ = "No win";
    color_ = riftDim();
    if (s[0] == s[1] && s[1] == s[2]) {
        win_ = kPayout[s[0]];
        wins_ = 7;
        message_ = s[0] == SYM_SEVEN ? String("JACKPOT 777!") : String(kNames[s[0]]) + " x3!";
        color_ = s[0] == SYM_SEVEN ? RIFT_RGB565(255, 210, 60) : RIFT_MINT;
    } else if (sevens == 2) {
        win_ = 2;
        for (int r = 0; r < kReels; r++)
            if (s[r] == SYM_SEVEN) wins_ |= 1u << r;
        message_ = "Two 7s!";
        color_ = RIFT_AMBER;
    }
    if (win_) {
        balance_ += bet * win_;
        message_ = message_ + "  +" + String((int)(bet * win_));
    }
    if (balance_ <= 0) {
        balance_ = shown_ = 1000;
        message_ = "Refilled!";
        color_ = bruceConfig.secColor;
        drawHeader();
    }
    drawMessage();
}

void RiftCasino::update(uint32_t now) {
    if (spinning_) {
        bool all = true;
        for (int r = 0; r < kReels; r++) {
            const uint32_t t = now - start_;
            if (t >= dur_[r]) {
                pos_[r] = to_[r];
                landed_[r] = true;
            } else {
                pos_[r] = from_[r] + (to_[r] - from_[r]) * easeReel((float)t / dur_[r]);
                all = false;
            }
        }
        if (all) {
            spinning_ = false;
            // keep the positions small so float precision never degrades
            for (int r = 0; r < kReels; r++) pos_[r] = (float)((int)lroundf(pos_[r]) % kStripLen);
            evaluate(now);
        }
    }
    if (shown_ < balance_) { // count the winnings up
        shown_ += max(1L, (balance_ - shown_) / 6);
        drawHeader();
    }
    render(now);
}

void riftCasino() {
    RiftCasino *game = new RiftCasino(); // keep it off the stack
    if (!game->begin()) {
        delete game;
        return;
    }
    game->drawScreen();
    while (true) {
        if (check(EscPress)) break;
        if (check(PrevPress) && !game->spinning()) game->changeBet();
        const bool press = check(NextPress) | check(SelPress);
        if (press && !game->spinning()) game->spin(millis());
        game->update(millis());
        delay(15);
    }
    delete game;
}
