#pragma once

#include <raylib.h>

class camera_3d;
class targetable;

// Screen-space locked-target marker: four arcs around the target, plus an edge
// chevron when the target is outside the viewport.
class target_marker {
public:
    void draw(const camera_3d& camera, int width, int height,
              const targetable& target, float distance_km, float progress,
              bool locked) const;
    bool contains(const camera_3d& camera, int width, int height,
                  const targetable& target, float progress,
                  Vector2 point) const;
};
