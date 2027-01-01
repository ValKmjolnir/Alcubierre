#include "ui/cargo_window.hpp"

#include <algorithm>
#include <cstdio>

#include "economy/economy.hpp"
#include "ship/player_fleet.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr int kSingleWidth = 460;
constexpr int kSingleHeight = 340;
constexpr int kDualWidth = 780;
constexpr int kDualHeight = 400;
constexpr int kMargin = 24;
constexpr int kPadding = 14;
constexpr int kHeaderHeight = 58;
constexpr int kPaneHeaderHeight = 24;
constexpr int kColumnHeaderHeight = 18;
constexpr int kRowHeight = 22;
constexpr int kQtyColumn = 48;
constexpr int kSizeColumn = 74;
constexpr int kFooterHeight = 18;

const Color kBackground { 10, 14, 20, 230 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kStripe { 20, 30, 42, 90 };
const Color kRowHover { 0, 221, 255, 26 };
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

void draw_fit_text(const char* text, int x, int y, int max_width,
                   int font_size, int min_font, Color color) {
    int font = font_size;
    while (font > min_font && MeasureText(text, font) > max_width) {
        font--;
    }
    DrawText(text, x, y, font, color);
}

}

void cargo_window::open(const char* title, const char* subtitle) {
    title_ = title ? title : "";
    subtitle_ = subtitle ? subtitle : "";
    visible_ = true;
    has_position_ = false;
    dragging_ = false;
    pressing_close_ = false;
    scroll_ship_ = 0;
    scroll_station_ = 0;
    item_count_ = 0;
    visible_rows_ = 0;
    transfer_enabled_ = false;
    pressed_pane_ = -1;
    pressed_row_ = -1;
    rect_ = {};
}

void cargo_window::set_station_subtitle(const char* subtitle) {
    station_subtitle_ = subtitle ? subtitle : "";
}

void cargo_window::close() {
    visible_ = false;
    has_position_ = false;
    dragging_ = false;
    pressing_close_ = false;
    scroll_ship_ = 0;
    scroll_station_ = 0;
    item_count_ = 0;
    visible_rows_ = 0;
    transfer_enabled_ = false;
    pressed_pane_ = -1;
    pressed_row_ = -1;
    rect_ = {};
}

bool cargo_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

void cargo_window::panel_size(bool dual, int& width, int& height) const {
    const float s = ui_metrics_current().hud_scale;
    const int margin = ui_scaled(kMargin, s, 8);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    const int left = ui_window_left_limit() + margin;
    width = std::min(
        ui_scaled(dual ? kDualWidth : kSingleWidth, s, dual ? 300 : 240),
        std::max(screen_width - left - margin, 1));
    height = std::min(
        ui_scaled(dual ? kDualHeight : kSingleHeight, s, 180),
        std::max(screen_height - 2 * margin, 1));
}

void cargo_window::layout_pane(pane_layout& pane, const Rectangle& bounds,
                               const layout& l) const {
    const float s = ui_metrics_current().hud_scale;
    pane = {};
    pane.bounds = bounds;
    pane.rows_top = int(bounds.y) + l.pane_header_height
        + l.column_header_height + ui_scaled(2, s, 1);
    pane.rows_bottom = int(bounds.y + bounds.height);
    pane.rows_visible = std::max(
        (pane.rows_bottom - pane.rows_top) / l.row_height, 0);
    pane.content_right = int(bounds.x + bounds.width) - ui_scaled(2, s, 1);
    pane.qty_right = pane.content_right - ui_scaled(2, s);
    pane.size_right = pane.qty_right - ui_scaled(kQtyColumn, s, 28);
    pane.item_left = int(bounds.x) + ui_scaled(6, s, 3);
}

cargo_window::layout cargo_window::layout_for(
    const Rectangle& panel, bool dual) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(kPadding, s, 6);
    l.header_height = ui_scaled(kHeaderHeight, s, 30);
    l.pane_header_height = ui_scaled(kPaneHeaderHeight, s, 16);
    l.column_header_height = ui_scaled(kColumnHeaderHeight, s, 12);
    l.row_height = ui_scaled(kRowHeight, s, 12);
    l.footer_height = dual && transfer_enabled_
        ? ui_scaled(kFooterHeight, s, 12) : 0;
    l.dual = dual;

    const int gap = ui_scaled(12, s, 6);
    const float content_width = panel.width - 2.0f * float(l.padding);
    const int content_top = int(panel.y) + l.header_height
        + ui_scaled(4, s, 2);
    const int content_bottom = int(panel.y + panel.height) - l.padding
        - l.footer_height;
    const float content_height = float(
        std::max(content_bottom - content_top, 1));
    if (dual) {
        l.pane_gap = float(gap);
        const float pane_width =
            std::max((content_width - float(gap)) * 0.5f, 1.0f);
        const Rectangle ship_bounds {
            panel.x + float(l.padding), float(content_top),
            pane_width, content_height
        };
        const Rectangle station_bounds {
            ship_bounds.x + pane_width + float(gap), float(content_top),
            pane_width, content_height
        };
        layout_pane(l.ship, ship_bounds, l);
        layout_pane(l.station, station_bounds, l);
    } else {
        const Rectangle ship_bounds {
            panel.x + float(l.padding), float(content_top),
            content_width, content_height
        };
        layout_pane(l.ship, ship_bounds, l);
    }
    return l;
}

cargo_window_result cargo_window::update(
    const std::vector<cargo_entry>& ship_items,
    const std::vector<cargo_entry>* station_items, bool allow_transfer) {
    cargo_window_result result;
    if (!visible_) {
        return result;
    }
    const bool dual = station_items != nullptr;
    transfer_enabled_ = allow_transfer;
    if (!transfer_enabled_) {
        pressed_pane_ = -1;
        pressed_row_ = -1;
    }

    int width = 0;
    int height = 0;
    panel_size(dual, width, height);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    const float min_x = float(ui_window_left_limit());
    const float max_x = std::max(
        float(screen_width - width), min_x);
    if (!has_position_ || int(rect_.width) != width
        || int(rect_.height) != height) {
        const float x = std::clamp(
            float((screen_width - width) / 2), min_x, max_x);
        rect_ = {
            x,
            float((screen_height - height) / 2),
            float(width),
            float(height)
        };
        has_position_ = true;
        dragging_ = false;
    }

    layout l = layout_for(rect_, dual);
    const Vector2 mouse = GetMousePosition();
    const Rectangle close_rect = close_button_rect(rect_);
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
        const float max_y = float(std::max(screen_height - height, 0));
        rect_.x = std::clamp(mouse.x - drag_offset_.x, min_x, max_x);
        rect_.y = std::clamp(mouse.y - drag_offset_.y, 0.0f, max_y);
        l = layout_for(rect_, dual);
    }
    rect_.x = std::clamp(rect_.x, min_x, max_x);
    rect_.y = std::clamp(
        rect_.y, 0.0f, float(std::max(screen_height - height, 0)));
    l = layout_for(rect_, dual);

    item_count_ = static_cast<int>(ship_items.size());
    visible_rows_ = l.ship.rows_visible;

    const int ship_max_scroll = std::max(
        item_count_ - l.ship.rows_visible, 0);
    const int station_max_scroll = dual
        ? std::max(int(station_items->size()) - l.station.rows_visible, 0)
        : 0;
    if (CheckCollisionPointRec(mouse, l.panel)) {
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            const int step = wheel > 0.0f ? -1 : 1;
            if (CheckCollisionPointRec(mouse, l.ship.bounds)) {
                scroll_ship_ += step;
            } else if (dual
                       && CheckCollisionPointRec(mouse, l.station.bounds)) {
                scroll_station_ += step;
            }
        }
    }
    scroll_ship_ = std::clamp(scroll_ship_, 0, ship_max_scroll);
    scroll_station_ = std::clamp(
        scroll_station_, 0, station_max_scroll);

    const bool clickable = transfer_enabled_ && dual;
    const auto row_at = [&](const pane_layout& pane,
                            const std::vector<cargo_entry>& items,
                            int scroll) -> int {
        if (!clickable) {
            return -1;
        }
        if (!CheckCollisionPointRec(mouse, {
                pane.bounds.x + 1.0f, float(pane.rows_top),
                pane.bounds.width - 2.0f,
                float(pane.rows_bottom - pane.rows_top) })) {
            return -1;
        }
        const int visible = int(mouse.y - float(pane.rows_top))
            / l.row_height;
        if (visible < 0 || visible >= pane.rows_visible) {
            return -1;
        }
        const int index = scroll + visible;
        return index < int(items.size()) ? index : -1;
    };
    const int hover_ship = row_at(l.ship, ship_items, scroll_ship_);
    const int hover_station = dual
        ? row_at(l.station, *station_items, scroll_station_) : -1;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (hover_ship >= 0) {
            pressed_pane_ = 0;
            pressed_row_ = hover_ship;
        } else if (hover_station >= 0) {
            pressed_pane_ = 1;
            pressed_row_ = hover_station;
        } else {
            pressed_pane_ = -1;
            pressed_row_ = -1;
        }
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        if (pressed_row_ >= 0 && pressed_pane_ >= 0) {
            const int hover = pressed_pane_ == 0
                ? hover_ship : hover_station;
            if (hover == pressed_row_) {
                const std::vector<cargo_entry>& items = pressed_pane_ == 0
                    ? ship_items : *station_items;
                const cargo_entry& entry = items[pressed_row_];
                result.transferred = true;
                result.direction = pressed_pane_ == 0
                    ? cargo_transfer::to_station
                    : cargo_transfer::to_ship;
                result.item_id = entry.item_id.c_str();
                result.count = entry.count;
            }
        }
        pressed_pane_ = -1;
        pressed_row_ = -1;
    }
    return result;
}

void cargo_window::draw(
    const std::vector<cargo_entry>& ship_items,
    const std::vector<cargo_entry>* station_items) const {
    if (!visible_) {
        return;
    }

    const ui_metrics& m = ui_metrics_current();
    const float s = m.hud_scale;
    const bool dual = station_items != nullptr;
    const layout l = layout_for(rect_, dual);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int panel_width = int(l.panel.width);
    const int panel_height = int(l.panel.height);
    const Vector2 mouse = GetMousePosition();

    DrawRectangle(x, y, panel_width, panel_height, kBackground);
    DrawRectangle(x, y, panel_width, l.header_height, kHeaderFill);
    DrawRectangleLines(x, y, panel_width, panel_height, kBorder);
    DrawLine(x, y + l.header_height, x + panel_width - 1,
             y + l.header_height, kDivider);

    const int title_font = ui_scaled(18, s, 12);
    const int sub_font = ui_scaled(12, s, 9);
    const int label_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int pane_title_font = ui_scaled(12, s, 9);

    DrawText(title_.c_str(), x + l.padding, y + ui_scaled(8, s, 4),
             title_font, WHITE);
    draw_fit_text(subtitle_.c_str(), x + l.padding,
                  y + ui_scaled(32, s, 19),
                  panel_width - 2 * l.padding, sub_font, 8, kText);

    const Rectangle close_rect = close_button_rect(l.panel);
    draw_close_button(
        close_rect, CheckCollisionPointRec(mouse, close_rect));

    if (dual) {
        const int divider_x = int(l.station.bounds.x
            - l.pane_gap * 0.5f);
        const int top = int(l.ship.bounds.y);
        const int bottom = int(l.ship.bounds.y + l.ship.bounds.height);
        DrawLine(divider_x, top, divider_x, bottom, kDivider);
    }

    const bool clickable = transfer_enabled_ && dual;
    const auto row_at = [&](const pane_layout& pane,
                            const std::vector<cargo_entry>& items,
                            int scroll) -> int {
        if (!clickable) {
            return -1;
        }
        if (!CheckCollisionPointRec(mouse, {
                pane.bounds.x + 1.0f, float(pane.rows_top),
                pane.bounds.width - 2.0f,
                float(pane.rows_bottom - pane.rows_top) })) {
            return -1;
        }
        const int visible = int(mouse.y - float(pane.rows_top))
            / l.row_height;
        if (visible < 0 || visible >= pane.rows_visible) {
            return -1;
        }
        const int index = scroll + visible;
        return index < int(items.size()) ? index : -1;
    };

    const auto draw_pane = [&](const pane_layout& pane,
                               const char* pane_title,
                               const char* pane_subtitle,
                               const std::vector<cargo_entry>& items,
                               int scroll, int hover_index) {
        const int pane_x = int(pane.bounds.x);
        const int pane_right = int(pane.bounds.x + pane.bounds.width);
        const int text_right = pane_right - ui_scaled(2, s, 1);

        char heading[192];
        if (pane_subtitle && pane_subtitle[0] != '\0') {
            snprintf(heading, sizeof(heading), "%s  -  %s",
                     pane_title, pane_subtitle);
        } else {
            snprintf(heading, sizeof(heading), "%s", pane_title);
        }
        char count_text[32];
        if (items.empty()) {
            snprintf(count_text, sizeof(count_text), "EMPTY");
        } else if (items.size() == 1) {
            snprintf(count_text, sizeof(count_text), "1 ITEM");
        } else {
            snprintf(count_text, sizeof(count_text), "%d ITEMS",
                     static_cast<int>(items.size()));
        }
        const int count_width = MeasureText(count_text, label_font) + 8;
        draw_fit_text(heading, pane_x, int(pane.bounds.y), 
                      std::max(text_right - pane_x - count_width, 20),
                      pane_title_font, 8, kAccent);
        draw_right(count_text, text_right, int(pane.bounds.y), label_font,
                   kMuted);
        DrawLine(pane_x, int(pane.bounds.y) + l.pane_header_height,
                 pane_right, int(pane.bounds.y) + l.pane_header_height,
                 kDivider);

        const int column_y = int(pane.bounds.y) + l.pane_header_height
            + (l.column_header_height - label_font) / 2;
        DrawText("ITEM", pane.item_left, column_y, label_font, kMuted);
        draw_right("TYPE", pane.size_right, column_y, label_font, kMuted);
        draw_right("QTY", pane.qty_right, column_y, label_font, kMuted);

        if (items.empty()) {
            const int empty_font = ui_scaled(12, s, 9);
            const char* empty = "No items in this storage";
            const int list_top = pane.rows_top;
            const int list_height = std::max(
                pane.rows_bottom - pane.rows_top, 0);
            const int empty_x = pane_x
                + (int(pane.bounds.width)
                   - MeasureText(empty, empty_font)) / 2;
            DrawText(empty, empty_x,
                     list_top + (list_height - empty_font) / 2,
                     empty_font, kMuted);
            return;
        }

        const int row_count = static_cast<int>(items.size());
        for (int visible = 0; visible < pane.rows_visible; visible++) {
            const int index = scroll + visible;
            if (index >= row_count) {
                break;
            }
            const cargo_entry& entry = items[index];
            const item_def* item = find_item(entry.item_id.c_str());
            const char* name = item ? item->name : entry.item_id.c_str();
            const char* type = item
                ? item_kind_label(item->kind) : "--";

            const int row_y = pane.rows_top + visible * l.row_height;
            if ((index % 2) == 1) {
                DrawRectangle(pane_x, row_y, int(pane.bounds.width),
                              l.row_height, kStripe);
            }
            if (hover_index == index) {
                DrawRectangle(pane_x, row_y, int(pane.bounds.width),
                              l.row_height, kRowHover);
            }
            const int text_y = row_y + (l.row_height - row_font) / 2;
            draw_fit_text(name, pane.item_left, text_y,
                          std::max(pane.size_right - pane.item_left - 6, 20),
                          row_font, 8, kTextBright);
            draw_right(type, pane.size_right, text_y, label_font, kMuted);

            char qty[32];
            snprintf(qty, sizeof(qty), "x%d", entry.count);
            draw_right(qty, pane.qty_right, text_y, row_font, kText);
        }

        if (row_count > pane.rows_visible && pane.rows_visible > 0) {
            const int track_x = pane_right - ui_scaled(4, s, 3);
            const int track_top = pane.rows_top;
            const int track_height = pane.rows_visible * l.row_height;
            DrawRectangle(track_x, track_top, ui_scaled(2, s, 1),
                          track_height, kTrack);
            const int thumb_height = std::max(
                ui_scaled(8, s, 4),
                track_height * pane.rows_visible / row_count);
            const int max_scroll = std::max(
                row_count - pane.rows_visible, 1);
            const int thumb_y = track_top
                + (track_height - thumb_height) * scroll / max_scroll;
            DrawRectangle(track_x, thumb_y, ui_scaled(2, s, 1),
                          thumb_height, kThumb);
        }
    };

    draw_pane(l.ship, "SHIP HOLD", nullptr, ship_items, scroll_ship_,
              row_at(l.ship, ship_items, scroll_ship_));
    if (dual) {
        draw_pane(l.station, "STATION STORAGE",
                  station_subtitle_.c_str(), *station_items,
                  scroll_station_,
                  row_at(l.station, *station_items, scroll_station_));
    }

    if (dual && transfer_enabled_) {
        const int hint_font = ui_scaled(10, s, 8);
        const char* hint = "CLICK ITEM TO TRANSFER";
        DrawText(hint, x + l.padding,
                 int(l.panel.y + l.panel.height) - l.padding - hint_font,
                 hint_font, kMuted);
    }
}
