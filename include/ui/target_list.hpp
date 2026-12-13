#pragma once

#include <raylib.h>

#include <vector>

#include "ui/modal_stack.hpp"
#include "ui/ui_window.hpp"

class ship;

// Draggable "overview" window listing every lockable ship in the scene, sorted
// by distance. Clicking a row hands the ship back to the game, which owns the
// actual lock flow. Also draws its own 64x64 toggle tile next to the grid one.
class target_list: public modal_layer {
public:
    target_list();

    void set_visible(bool flag);
    bool get_visible() const { return panel.get_visible(); }
    bool captures_mouse() const {
        return panel.get_visible() && (pressed_ship_ != nullptr || panel.captures_mouse());
    }

    bool visible() const override { return panel.get_visible(); }
    bool captures_pointer() const override { return captures_mouse(); }

    Rectangle toggle_rect(const Rectangle& status_bounds) const;
    bool contains_toggle(const Rectangle& status_bounds, int x, int y) const;
    void draw_toggle(const Rectangle& status_bounds) const;

    // Refreshes rows and handles row clicks; returns the ship clicked this
    // frame (nullptr when nothing was selected).
    ship* update(const std::vector<ship*>& lockables, const ship* target,
                 const Vector3& player_position, const ship* player);
    void draw(const ship* target);

private:
    struct row {
        ship* target = nullptr;
        float km = 0.0f;
        bool locking = false;
        bool locked = false;
        float progress = 0.0f;
    };

    int row_at(int x, int y) const;

    ui_window panel;
    std::vector<row> rows_;
    ship* pressed_ship_ = nullptr;
};
