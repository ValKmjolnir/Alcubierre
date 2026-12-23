#include "ui/cargo_window.hpp"

#include <algorithm>
#include <cstdio>

#include "economy/economy.hpp"
#include "ship/player_fleet.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr int kPanelWidth = 460;
constexpr int kPanelHeight = 340;
constexpr int kMargin = 24;
constexpr int kPadding = 14;
constexpr int kHeaderHeight = 58;
constexpr int kColumnHeaderHeight = 18;
constexpr int kRowHeight = 22;
constexpr int kQtyColumn = 48;
constexpr int kSizeColumn = 74;
constexpr int kFooterHeight = 18;

const Color kBackground { 10, 14, 20, 230 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kStripe { 20, 30, 42, 90 };
const Color kRowHover { 0, 221, 255, 26 };
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };

void draw_right(const char* text, int right_x, int y, int font_size, Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size, color);
}

Rectangle close_button_rect(const Rectangle& panel, int header_height, float s) {
    (void)header_height;
    const int size = ui_scaled(20, s, 10);
    const int margin = ui_scaled(8, s, 4);
    return {
        panel.x + panel.width - margin - size,
        panel.y + margin,
        float(size), float(size)
    };
}

}

void cargo_window::open(const char* title, const char* subtitle,
                        cargo_side side) {
    title_ = title ? title : "";
    subtitle_ = subtitle ? subtitle : "";
    side_ = side;
    visible_ = true;
    has_position_ = false;
    dragging_ = false;
    pressing_close_ = false;
    scroll_ = 0;
    item_count_ = 0;
    visible_rows_ = 0;
    transfer_enabled_ = false;
    pressed_row_ = -1;
    rect_ = {};
}

void cargo_window::set_side(cargo_side side) {
    side_ = side;
    has_position_ = false;
    dragging_ = false;
}

void cargo_window::close() {
    visible_ = false;
    has_position_ = false;
    dragging_ = false;
    pressing_close_ = false;
    scroll_ = 0;
    item_count_ = 0;
    visible_rows_ = 0;
    transfer_enabled_ = false;
    pressed_row_ = -1;
    rect_ = {};
}

bool cargo_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

void cargo_window::panel_size(int& width, int& height) const {
    const float s = ui_metrics_current().hud_scale;
    const int margin = ui_scaled(kMargin, s, 8);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    width = std::min(
        ui_scaled(kPanelWidth, s, 240),
        std::max(screen_width - 2 * margin, 1));
    height = std::min(
        ui_scaled(kPanelHeight, s, 180),
        std::max(screen_height - 2 * margin, 1));
}

cargo_window::layout cargo_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(kPadding, s, 6);
    l.header_height = ui_scaled(kHeaderHeight, s, 30);
    l.column_header_height = ui_scaled(kColumnHeaderHeight, s, 12);
    l.row_height = ui_scaled(kRowHeight, s, 12);
    l.rows_top = int(l.panel.y) + l.header_height + l.column_header_height
        + ui_scaled(4, s);
    l.rows_bottom = int(l.panel.y + l.panel.height) - l.padding
        - (transfer_enabled_ ? ui_scaled(kFooterHeight, s, 12) : 0);
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 0);
    l.content_right = int(l.panel.x + l.panel.width) - l.padding;
    l.qty_right = l.content_right - ui_scaled(2, s);
    l.size_right = l.qty_right - ui_scaled(kQtyColumn, s, 28);
    l.item_left = int(l.panel.x) + l.padding + ui_scaled(2, s);
    return l;
}

cargo_window_result cargo_window::update(
    const std::vector<cargo_entry>& items, bool allow_transfer) {
    cargo_window_result result;
    if (!visible_) {
        return result;
    }
    transfer_enabled_ = allow_transfer;
    if (!transfer_enabled_) {
        pressed_row_ = -1;
    }

    int width = 0;
    int height = 0;
    panel_size(width, height);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    if (!has_position_ || int(rect_.width) != width
        || int(rect_.height) != height) {
        const float s = ui_metrics_current().hud_scale;
        const int gap = ui_scaled(16, s, 6);
        float x = float((screen_width - width) / 2);
        if (side_ == cargo_side::left) {
            x = float(screen_width) * 0.5f - width - gap * 0.5f;
        } else if (side_ == cargo_side::right) {
            x = float(screen_width) * 0.5f + gap * 0.5f;
        }
        x = std::clamp(x, 0.0f,
                       float(std::max(screen_width - width, 0)));
        rect_ = {
            x,
            float((screen_height - height) / 2),
            float(width),
            float(height)
        };
        has_position_ = true;
        dragging_ = false;
    }

    layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const float s = ui_metrics_current().hud_scale;
    const Rectangle close_rect =
        close_button_rect(rect_, l.header_height, s);
    const bool over_close = CheckCollisionPointRec(mouse, close_rect);
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && over_close) {
        pressing_close_ = true;
    }
    if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        if (pressing_close_) {
            pressing_close_ = false;
            if (over_close) {
                close();
                return result;
            }
        }
        dragging_ = false;
    }
    const Rectangle title_bar {
        rect_.x, rect_.y, rect_.width, float(l.header_height)
    };
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !over_close
        && !pressing_close_
        && CheckCollisionPointRec(mouse, title_bar)) {
        dragging_ = true;
        drag_offset_ = {
            mouse.x - rect_.x,
            mouse.y - rect_.y
        };
    }
    if (dragging_) {
        const float max_x = float(std::max(screen_width - width, 0));
        const float max_y = float(std::max(screen_height - height, 0));
        rect_.x = std::clamp(mouse.x - drag_offset_.x, 0.0f, max_x);
        rect_.y = std::clamp(mouse.y - drag_offset_.y, 0.0f, max_y);
        l = layout_for(rect_);
    }
    rect_.x = std::clamp(rect_.x, 0.0f, float(std::max(screen_width - width, 0)));
    rect_.y = std::clamp(rect_.y, 0.0f, float(std::max(screen_height - height, 0)));
    l = layout_for(rect_);

    item_count_ = static_cast<int>(items.size());
    visible_rows_ = l.rows_visible;

    const int max_scroll = std::max(item_count_ - visible_rows_, 0);
    if (CheckCollisionPointRec(mouse, l.panel)) {
        const float wheel = GetMouseWheelMove();
        if (wheel > 0.0f) {
            scroll_--;
        } else if (wheel < 0.0f) {
            scroll_++;
        }
    }
    scroll_ = std::clamp(scroll_, 0, max_scroll);

    int hover_row = -1;
    if (transfer_enabled_
        && CheckCollisionPointRec(mouse, {
               l.panel.x + 1.0f, float(l.rows_top),
               l.panel.width - 2.0f,
               float(l.rows_bottom - l.rows_top) })) {
        const int visible = int(mouse.y - float(l.rows_top)) / l.row_height;
        if (visible >= 0 && visible < l.rows_visible) {
            const int index = scroll_ + visible;
            if (index < item_count_) {
                hover_row = index;
            }
        }
    }
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_row_ = hover_row;
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        if (pressed_row_ >= 0 && pressed_row_ == hover_row) {
            const cargo_entry& entry = items[pressed_row_];
            result.transferred = true;
            result.item_id = entry.item_id.c_str();
            result.count = entry.count;
        }
        pressed_row_ = -1;
    }
    return result;
}

void cargo_window::draw(const std::vector<cargo_entry>& items) const {
    if (!visible_) {
        return;
    }

    const ui_metrics& m = ui_metrics_current();
    const float s = m.hud_scale;
    const layout l = layout_for(rect_);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int panel_width = int(l.panel.width);
    const int panel_height = int(l.panel.height);

    DrawRectangle(x, y, panel_width, panel_height, kBackground);
    DrawRectangle(x, y, panel_width, l.header_height, kHeaderFill);
    DrawRectangleLines(x, y, panel_width, panel_height, kBorder);
    DrawLine(x, y + l.header_height, x + panel_width - 1,
             y + l.header_height, kDivider);

    const int title_font = ui_scaled(18, s, 12);
    const int sub_font = ui_scaled(12, s, 9);
    const int label_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);

    DrawText(title_.c_str(), x + l.padding, y + ui_scaled(8, s, 4),
             title_font, WHITE);
    DrawText(subtitle_.c_str(), x + l.padding, y + ui_scaled(32, s, 19),
             sub_font, kText);

    char count_text[32];
    if (items.empty()) {
        snprintf(count_text, sizeof(count_text), "EMPTY");
    } else if (items.size() == 1) {
        snprintf(count_text, sizeof(count_text), "1 ITEM");
    } else {
        snprintf(count_text, sizeof(count_text), "%d ITEMS",
                 static_cast<int>(items.size()));
    }
    draw_right(count_text, x + panel_width - l.padding,
               y + ui_scaled(34, s, 20), label_font, kMuted);

    const Rectangle close_rect =
        close_button_rect(l.panel, l.header_height, s);
    if (CheckCollisionPointRec(GetMousePosition(), close_rect)) {
        DrawRectangleRec(close_rect, Color { 0, 221, 255, 50 });
    }
    const bool hot = CheckCollisionPointRec(GetMousePosition(), close_rect);
    const Color close_color = hot ? Color { 255, 255, 255, 255 } : kText;
    const float cx = close_rect.x + close_rect.width * 0.5f;
    const float cy = close_rect.y + close_rect.height * 0.5f;
    const float r = close_rect.width * 0.28f;
    DrawLineEx({ cx - r, cy - r }, { cx + r, cy + r }, 1.5f, close_color);
    DrawLineEx({ cx - r, cy + r }, { cx + r, cy - r }, 1.5f, close_color);

    const int column_y = y + l.header_height
        + (l.column_header_height - label_font) / 2;
    DrawText("ITEM", l.item_left, column_y, label_font, kMuted);
    draw_right("TYPE", l.size_right, column_y, label_font, kMuted);
    draw_right("QTY", l.qty_right, column_y, label_font, kMuted);

    if (items.empty()) {
        const int empty_font = ui_scaled(12, s, 9);
        const char* empty = "No items in this storage";
        const int list_top = l.rows_top;
        const int list_height = std::max(l.rows_bottom - l.rows_top, 0);
        DrawText(empty,
                 x + (panel_width - MeasureText(empty, empty_font)) / 2,
                 list_top + (list_height - empty_font) / 2,
                 empty_font, kMuted);
        return;
    }

    const int row_count = static_cast<int>(items.size());
    for (int visible = 0; visible < l.rows_visible; visible++) {
        const int index = scroll_ + visible;
        if (index >= row_count) {
            break;
        }
        const cargo_entry& entry = items[index];
        const item_def* item = find_item(entry.item_id.c_str());
        const char* name = item ? item->name : entry.item_id.c_str();
        const char* type = item ? item_kind_label(item->kind) : "--";

        const int row_y = l.rows_top + visible * l.row_height;
        if ((index % 2) == 1) {
            DrawRectangle(x + 1, row_y, panel_width - 2, l.row_height, kStripe);
        }
        if (transfer_enabled_ && CheckCollisionPointRec(
                GetMousePosition(),
                { l.panel.x + 1.0f, float(row_y),
                  l.panel.width - 2.0f, float(l.row_height) })) {
            DrawRectangle(x + 1, row_y, panel_width - 2, l.row_height,
                          kRowHover);
        }
        const int text_y = row_y + (l.row_height - row_font) / 2;
        DrawText(name, l.item_left, text_y, row_font, kTextBright);
        draw_right(type, l.size_right, text_y, label_font, kMuted);

        char qty[32];
        snprintf(qty, sizeof(qty), "x%d", entry.count);
        draw_right(qty, l.qty_right, text_y, row_font, kText);
    }

    if (row_count > l.rows_visible && l.rows_visible > 0) {
        const int track_x = x + panel_width - ui_scaled(4, s, 3);
        const int track_top = l.rows_top;
        const int track_height = l.rows_visible * l.row_height;
        DrawRectangle(track_x, track_top, ui_scaled(2, s, 1),
                      track_height, kTrack);
        const int thumb_height = std::max(
            ui_scaled(8, s, 4),
            track_height * l.rows_visible / row_count);
        const int max_scroll = std::max(row_count - l.rows_visible, 1);
        const int thumb_y = track_top
            + (track_height - thumb_height) * scroll_ / max_scroll;
        DrawRectangle(track_x, thumb_y, ui_scaled(2, s, 1),
                      thumb_height, kThumb);
    }

    if (transfer_enabled_) {
        const int hint_font = ui_scaled(10, s, 8);
        const char* hint = "CLICK ITEM TO TRANSFER";
        DrawText(hint, x + l.padding,
                 int(l.panel.y + l.panel.height) - l.padding - hint_font,
                 hint_font, kMuted);
    }
}
