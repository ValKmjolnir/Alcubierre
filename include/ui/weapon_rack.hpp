#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

class ship;

// Module rack to the right of the circular hull status dial: a fixed 5x3
// grid of circular buttons, vertically centred on the dial. Buttons show a
// weapon glyph instead of text. Left click toggles online/offline, right
// click toggles overload. Buttons carry a damage arc (top) and a heat arc
// (bottom). The grid shrinks its buttons when the window is too narrow to
// fit them between the dial and the target card / screen edge.
class weapon_rack: public modal_layer {
public:
    // The rack's layout depends on the status bar and the target card; the
    // game refreshes it once per frame before routing the mouse.
    void set_layout(const Rectangle& status_bounds, const Rectangle& avoid,
                    const ship* player);

    bool visible() const override { return true; }
    bool captures_pointer() const override;

    bool contains(const Rectangle& status_bounds, const Rectangle& avoid,
                  int x, int y) const;

    void update(ship& player, const Rectangle& status_bounds,
                const Rectangle& avoid);
    void draw(const ship& player, const Rectangle& status_bounds,
              const Rectangle& avoid) const;

private:
    int pressed_slot_ = -1;
    Rectangle layout_status_ {};
    Rectangle layout_avoid_ {};
    const ship* layout_player_ = nullptr;
};
