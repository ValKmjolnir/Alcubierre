#pragma once

#include <raylib.h>

#include <vector>

struct skill_state;

enum class skills_tree_action {
    none,
    train,
    queue,
    dequeue
};

struct skills_tree_result {
    skills_tree_action action = skills_tree_action::none;
    int index = -1;
};

// Reusable prerequisite tech tree: derives columns and vertical placement
// from the skill definitions and owns its selection, scrolling and panning.
class skills_tree_view {
public:
    void reset();
    bool interacting() const {
        return panning_ || pressed_kind_ != press_kind::none;
    }

    skills_tree_result update(const skill_state& skills,
                              const Rectangle& area);
    void draw(const skill_state& skills, const Rectangle& area) const;

private:
    struct node_box {
        int skill = -1;
        int depth = 0;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct layout {
        Rectangle viewport {};
        Rectangle action {};
        Rectangle dequeue {};
        int detail_top = 0;
        int detail_height = 0;
        int action_height = 0;
        float content_width = 0.0f;
        float content_height = 0.0f;
        float node_width = 0.0f;
        float node_height = 0.0f;
        float column_gap = 0.0f;
        float row_gap = 0.0f;
        std::vector<node_box> nodes;
    };

    enum class press_kind {
        none,
        node,
        action,
        dequeue,
        pan
    };

    layout layout_for(const Rectangle& area) const;
    int node_at(const layout& l, Vector2 mouse) const;
    Rectangle node_rect(const layout& l, const node_box& box) const;

    int selected_ = 0;
    float scroll_x_ = 0.0f;
    float scroll_y_ = 0.0f;
    bool panning_ = false;
    Vector2 pan_origin_ {};
    float pan_scroll_x_ = 0.0f;
    float pan_scroll_y_ = 0.0f;
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
};
