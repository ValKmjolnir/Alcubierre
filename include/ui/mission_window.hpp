#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

class station_storage;
struct mission_state;
struct reputation_state;

enum class mission_window_action {
    none,
    accept,
    claim
};

struct mission_window_result {
    mission_window_action action = mission_window_action::none;
    int index = -1;
};

class mission_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    mission_window_result update(const mission_state& missions,
                                 const station_storage& storage,
                                 const reputation_state& reputation,
                                 const Rectangle& avoid);
    void draw(const mission_state& missions,
              const station_storage& storage,
              const reputation_state& reputation) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle action {};
        int padding = 0;
        int header_height = 0;
        int rows_top = 0;
        int rows_bottom = 0;
        int row_height = 0;
        int rows_visible = 0;
    };

    enum class press_kind {
        none,
        close,
        row,
        action
    };

    layout compute_layout(const Rectangle& avoid) const;
    layout layout_for(const Rectangle& panel) const;
    int row_at(const layout& l, Vector2 mouse, int row_count) const;

    bool visible_ = false;
    int selected_ = 0;
    int scroll_ = 0;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
};
