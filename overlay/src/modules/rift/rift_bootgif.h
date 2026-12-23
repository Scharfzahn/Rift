// Rift - custom boot screen: a GIF that plays instead of the portal.
//
// Looked for in this order: /boot.gif on the SD card, /boot.gif in the internal file system, and the
// "bootgif" flash partition, which the web flasher fills. Larger GIFs are scaled down to the screen,
// smaller ones are centred.
#pragma once

#include <stdint.h>

// Reads the GIF into memory. Call from the main task (it touches the SD card). False: none found.
bool riftGifLoad();

// Starts (or restarts, after the screen size changed) playback on a W x H screen.
bool riftGifBegin(int W, int H);

// Decodes the next frame. Returns the full W x H picture, or nullptr if the GIF is broken.
// last: this was the final frame, the next call starts over.
const uint16_t *riftGifNext(int &delayMs, bool &last);

// Frees everything.
void riftGifEnd();
