#pragma once

#include <raylib.h>

#include <string>
#include <vector>

#include "ui/modal_stack.hpp"

struct cargo_entry;

struct cargo_window_result {
    bool transferred = false;
    const char* item_id = nullptr;
    int count = 0;
};

enum class cargo_side {
    center,
    left,
    right
};

class cargo_window: public modal_layer {
public:
    void open(const char* title, const char* subtitle,
              cargo_side side = cargo_side::center);
    void close();
    void set_side(cargo_side side);

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    cargo_window_result update(const std::vector<cargo_entry>& items,
                               bool allow_transfer = false);
    void draw(const std::vector<cargo_entry>& items) const;

    Rectangle bounds() const { return rect_; }
    int item_count() const { return item_count_; }
    int visible_rows() const { return visible_rows_; }

private:
    struct layout {
        Rectangle panel {};
        int padding = 0;
        int header_height = 0;
        int column_header_height = 0;
        int rows_top = 0;
        int rows_bottom = 0;
        int row_height = 0;
        int rows_visible = 0;
        int item_left = 0;
        int size_right = 0;
        int qty_right = 0;
        int content_right = 0;
    };

    void panel_size(int& width, int& height) const;
    layout layout_for(const Rectangle& panel) const;

    std::string title_;
    std::string subtitle_;
    cargo_side side_ = cargo_side::center;
    bool visible_ = false;
    bool has_position_ = false;
    bool dragging_ = false;
    bool pressing_close_ = false;
    Vector2 drag_offset_ {};
    Rectangle rect_ {};
    int item_count_ = 0;
    int visible_rows_ = 0;
    int scroll_ = 0;
    bool transfer_enabled_ = false;
    int pressed_row_ = -1;
};
