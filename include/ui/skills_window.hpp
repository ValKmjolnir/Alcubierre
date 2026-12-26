#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

struct skill_state;

enum class skills_window_action {
    none,
    train,
    queue,
    dequeue
};

struct skills_window_result {
    skills_window_action action = skills_window_action::none;
    int index = -1;
};

// Draggable station window listing the skill catalog, current levels and
// training progress.
class skills_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    skills_window_result update(const skill_state& skills,
                                const Rectangle& avoid);
    void draw(const skill_state& skills) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle action {};
        Rectangle dequeue {};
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
        action,
        dequeue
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
