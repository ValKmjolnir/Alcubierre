#pragma once

#include <raylib.h>

// EVE-style jump indicator: a centred "WARP DRIVE ACTIVE" line above the HUD
// area with a thin progress bar for the current spool.
class warp_status {
public:
    void draw(int width, int height, float progress, float alpha) const;
};
