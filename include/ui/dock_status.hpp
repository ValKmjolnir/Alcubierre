#pragma once

#include <raylib.h>

// Centred bottom HUD status line shown above the ship status dial. Row 0 sits
// closest to the dial; higher rows stack upwards so simultaneous actions and
// transient notices never overlap.
class dock_status {
public:
    void draw(int window_width, int window_height, const char* message,
              float alpha, int row = 0) const;
};
