#pragma once

#include <raylib.h>

// Centred docking status line shown above the ship status panel while a dock
// request is pending or accepted.
class dock_status {
public:
    void draw(int window_width, int window_height, const char* message,
              float alpha) const;
};
