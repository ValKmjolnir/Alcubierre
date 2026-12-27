#pragma once

#include <raylib.h>

#include "clone/clone.hpp"
#include "ui/modal_stack.hpp"

class station_storage;

enum class clone_window_action {
    none,
    install,
    remove,
    update_home
};

struct clone_window_result {
    clone_window_action action = clone_window_action::none;
    const char* implant_id = nullptr;
    implant_slot slot = implant_slot::weapon;
};

// Draggable station window showing the medical clone location, the implant
// catalog and the current implant bonuses.
class clone_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    clone_window_result update(const clone_state& clone,
                               const station_storage& storage,
                               scene_id station, int aurels,
                               const Rectangle& avoid);
    void draw(const clone_state& clone, const station_storage& storage,
              scene_id station, int aurels) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle actions[3] {};
        int padding = 0;
        int header_height = 0;
        int rows_top = 0;
        int rows_bottom = 0;
        int row_height = 0;
        int rows_visible = 0;
        int summary_y = 0;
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
