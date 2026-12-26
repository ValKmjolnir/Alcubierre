#pragma once

#include <raylib.h>

#include <vector>

#include "ui/modal_stack.hpp"

class drone;
struct player_ship_state;

enum class drone_window_action {
    none,
    launch,
    recall_all,
    mine,
    engage
};

struct drone_window_result {
    drone_window_action action = drone_window_action::none;
};

struct drone_window_context {
    const player_ship_state* ship_state = nullptr;
    const std::vector<drone*>* deployed = nullptr;
    bool target_valid = false;
    float target_distance = 0.0f;
    bool mine_target_valid = false;
    float mine_target_distance = 0.0f;
    bool mining_skill = false;
    int max_active = 0;
    float control_range = 0.0f;
};

// Draggable drone bay window: launches and recalls drones and orders the
// launched ones to engage the locked target.
class drone_window: public modal_layer {
public:
    void open();
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    drone_window_result update(const drone_window_context& context);
    void draw(const drone_window_context& context) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle launch {};
        Rectangle recall {};
        Rectangle mine {};
        Rectangle engage {};
        int padding = 0;
        int header_height = 0;
        int content_top = 0;
        int row_height = 0;
    };

    enum class press_kind {
        none,
        close,
        launch,
        recall,
        mine,
        engage
    };

    layout initial_layout() const;
    layout layout_for(const Rectangle& panel) const;

    bool visible_ = false;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    Rectangle rect_ {};
};
