#pragma once

#include <raylib.h>

class ship;

// EVE-style module rack to the right of the hull status bar: a fixed 3x4 grid
// of square tiles. Left click toggles online/offline, right click toggles
// overload. Tiles carry a heat strip (bottom) and a damage strip (top right).
// The grid shrinks its tiles when the window is too narrow to fit them between
// the status bar and the target card / screen edge.
class weapon_rack {
public:
    bool contains(const Rectangle& status_bounds, const Rectangle& avoid,
                  const ship* player, int x, int y) const;
    bool captures_mouse(const Rectangle& status_bounds, const Rectangle& avoid,
                        const ship* player) const;

    void update(ship& player, const Rectangle& status_bounds,
                const Rectangle& avoid);
    void draw(const ship& player, const Rectangle& status_bounds,
              const Rectangle& avoid) const;

private:
    int pressed_slot_ = -1;
};
