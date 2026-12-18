// Rift - settings screens: primary/secondary colour, submenu list layout, font.
#pragma once

// Setup -> Colors: pick the primary or secondary colour from a palette, or fall back to Bruce's
// full RGB-channel picker for an exact custom value.
void riftColorsMenu();

// Setup -> Display & UI -> List Layout: vertical rail (a few entries + neighbours) or horizontal
// (one entry at a time, Prev/Next to switch). Applies to every Rift submenu.
void riftListLayoutMenu();

// Setup -> Display & UI -> Font: "Rift" (Orbitron titles, the default) or "Minimal" (plain sans
// titles). Applies everywhere a Rift screen draws a title (see rift_font.cpp's RF_TITLE).
void riftFontMenu();
