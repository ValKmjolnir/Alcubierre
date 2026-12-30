#pragma once

#include <raylib.h>

#include <vector>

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

// Draggable station window presenting the skill catalog as a prerequisite
// tech tree with training progress.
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
    struct node_box {
        int skill = -1;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle viewport {};
        Rectangle action {};
        Rectangle dequeue {};
        int padding = 0;
        int header_height = 0;
        int detail_height = 0;
        int action_height = 0;
        float content_width = 0.0f;
        float content_height = 0.0f;
        float node_width = 0.0f;
        float node_height = 0.0f;
        std::vector<node_box> nodes;
    };

    enum class press_kind {
        none,
        close,
        node,
        action,
        dequeue,
        pan
    };

    layout compute_layout(const Rectangle& avoid) const;
    layout layout_for(const Rectangle& panel) const;
    int node_at(const layout& l, Vector2 mouse) const;
    Rectangle node_rect(const layout& l, const node_box& box) const;

    bool visible_ = false;
    int selected_ = 0;
    float scroll_x_ = 0.0f;
    float scroll_y_ = 0.0f;
    bool dragging_ = false;
    bool panning_ = false;
    Vector2 drag_offset_ {};
    Vector2 pan_origin_ {};
    float pan_scroll_x_ = 0.0f;
    float pan_scroll_y_ = 0.0f;
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
};
