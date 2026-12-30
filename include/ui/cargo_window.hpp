#pragma once

#include <raylib.h>

#include <string>
#include <vector>

#include "ui/modal_stack.hpp"

struct cargo_entry;

enum class cargo_transfer {
    none,
    to_station,
    to_ship
};

struct cargo_window_result {
    bool transferred = false;
    cargo_transfer direction = cargo_transfer::none;
    const char* item_id = nullptr;
    int count = 0;
};

// Inventory window: always shows the ship hold and, when docked, adds the
// station storage pane beside it so items can be clicked to move both ways.
class cargo_window: public modal_layer {
public:
    void open(const char* title, const char* subtitle);
    void close();
    void set_station_subtitle(const char* subtitle);

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    cargo_window_result update(
        const std::vector<cargo_entry>& ship_items,
        const std::vector<cargo_entry>* station_items = nullptr,
        bool allow_transfer = false);
    void draw(
        const std::vector<cargo_entry>& ship_items,
        const std::vector<cargo_entry>* station_items = nullptr) const;

    Rectangle bounds() const { return rect_; }
    int item_count() const { return item_count_; }
    int visible_rows() const { return visible_rows_; }

private:
    struct pane_layout {
        Rectangle bounds {};
        int rows_top = 0;
        int rows_bottom = 0;
        int rows_visible = 0;
        int item_left = 0;
        int size_right = 0;
        int qty_right = 0;
        int content_right = 0;
    };

    struct layout {
        Rectangle panel {};
        int padding = 0;
        int header_height = 0;
        int pane_header_height = 0;
        int column_header_height = 0;
        int row_height = 0;
        int footer_height = 0;
        float pane_gap = 0.0f;
        bool dual = false;
        pane_layout ship {};
        pane_layout station {};
    };

    void panel_size(bool dual, int& width, int& height) const;
    layout layout_for(const Rectangle& panel, bool dual) const;
    void layout_pane(pane_layout& pane, const Rectangle& bounds,
                     const layout& l) const;

    std::string title_;
    std::string subtitle_;
    std::string station_subtitle_;
    bool visible_ = false;
    bool has_position_ = false;
    bool dragging_ = false;
    bool pressing_close_ = false;
    Vector2 drag_offset_ {};
    Rectangle rect_ {};
    int item_count_ = 0;
    int visible_rows_ = 0;
    int scroll_ship_ = 0;
    int scroll_station_ = 0;
    bool transfer_enabled_ = false;
    int pressed_pane_ = -1;
    int pressed_row_ = -1;
};
