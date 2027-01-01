#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "ui/modal_stack.hpp"

struct repair_window_context {
    const player_ship_state* ship = nullptr;
    const char* ship_name = "UNKNOWN";
    scene_id station = scene_id::station;
    ship_durability ship_current {};
    ship_durability ship_max {};
    float drone_durability_mult = 1.0f;
    int aurels = 0;
};

enum class repair_window_action {
    none,
    repair
};

struct repair_window_result {
    repair_window_action action = repair_window_action::none;
};

// Draggable station service window that repairs the docked ship and the
// drones stowed in its bay for a fee in Aurels.
class repair_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    repair_window_result update(const repair_window_context& ctx,
                                const Rectangle& avoid);
    void draw(const repair_window_context& ctx) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle action {};
        int padding = 0;
        int header_height = 0;
        int ship_top = 0;
        int ship_bar_height = 0;
        int drone_top = 0;
        int drone_row_height = 0;
        int summary_y = 0;
    };

    enum class press_kind {
        none,
        close,
        action
    };

    layout compute_layout(const Rectangle& avoid) const;
    layout layout_for(const Rectangle& panel) const;

    bool visible_ = false;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    Rectangle rect_ {};
};
