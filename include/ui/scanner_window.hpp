#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

struct scan_state;

enum class scanner_action {
    none,
    scan,
    warp
};

struct scanner_window_result {
    scanner_action action = scanner_action::none;
    int index = -1;
};

// Draggable probe scanner panel: lists the signals of the current system,
// starts a scan cycle on a selected signal and warps to resolved ones.
class scanner_window: public modal_layer {
public:
    void open();
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    scanner_window_result update(const scan_state& scan,
                                 const char* current_system);
    void draw(const scan_state& scan, const char* current_system) const;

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

    layout initial_layout() const;
    layout layout_for(const Rectangle& panel) const;
    int row_at(const layout& l, Vector2 mouse, int row_count) const;

    bool visible_ = false;
    int selected_ = -1;
    int scroll_ = 0;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
};
