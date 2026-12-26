#pragma once

#include <raylib.h>

#include <vector>

#include "ui/modal_stack.hpp"
#include "ui/ui_window.hpp"

class ship;
class targetable;
struct asteroid_rock;

// Draggable "overview" window listing every target in the scene, sorted by
// distance. Clicking a lockable row hands the target back to the game.
class target_list: public modal_layer {
public:
    target_list();

    void set_visible(bool flag);
    bool get_visible() const { return panel.get_visible(); }
    bool captures_mouse() const {
        return panel.get_visible()
            && (pressed_target_ != nullptr || panel.captures_mouse());
    }

    bool visible() const override { return panel.get_visible(); }
    bool captures_pointer() const override { return captures_mouse(); }
    bool take_close_request();

    // Refreshes rows and handles row clicks; returns the target clicked this
    // frame (nullptr when nothing was selected or the row is not lockable).
    targetable* update(const std::vector<ship*>& ships,
                       const std::vector<asteroid_rock*>& asteroids,
                       const targetable* target,
                       const Vector3& player_position, const ship* player,
                       bool allow_asteroids = false);
    void draw(const targetable* target);

    static bool is_lockable(const targetable& target, const ship* player);
    int row_count() const { return static_cast<int>(rows_.size()); }

private:
    struct row {
        targetable* target = nullptr;
        float km = 0.0f;
        bool locking = false;
        bool locked = false;
        bool can_lock = false;
        float progress = 0.0f;
    };

    int row_at(int x, int y) const;

    ui_window panel;
    std::vector<row> rows_;
    targetable* pressed_target_ = nullptr;
    bool close_requested_ = false;
};
