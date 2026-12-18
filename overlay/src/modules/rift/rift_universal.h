// Rift - Universal Remotes (Momentum-style).
//
// Pick a device category (TVs, Audio, Air Con, ...), pick a command (Power, Vol_up, ...)
// and Rift transmits that command for every device in the database, one after the other,
// until the device reacts. Press the back button to stop.
//
// Databases: /RiftIR/Universal/*.ir (Momentum / Flipper IR library files). They are written into the
// flash filesystem together with the firmware image, so no SD card is needed (an SD card works too).
#pragma once

void riftUniversalRemotes();
