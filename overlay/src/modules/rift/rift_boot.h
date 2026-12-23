// Rift - boot: the rotating portal IS the boot screen.
//
// riftBootStart() is called right after the display is up. It starts the portal animation in a
// background task, so it plays while Bruce's initialisation (storage, config, display setup, ...)
// runs in parallel. There is no separate "Booting" text and no extra waiting time afterwards.
// A custom boot.gif (see rift_bootgif.h) takes the portal's place.
#pragma once

// Starts the animation immediately (call right after tft.init()).
void riftBootStart();

// Protects display access: wrap every tft call that happens while the animation may still run
// (only the display re-configuration in setup()).
void riftBootLock();
void riftBootUnlock();

// Call after the display size/rotation may have changed (config loaded).
void riftBootRelayout();

// Initialisation is done: lets the animation finish (it zooms into the portal) and waits for it.
// Any key press skips the rest. Returns with the screen cleared for the main menu.
void riftBootFinish();

// Initialisation is done and no animation is wanted (instant boot): stops it at once.
void riftBootSkip();
