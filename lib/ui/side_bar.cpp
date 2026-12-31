#include "ui/side_bar.hpp"

#include <cstdio>

#include "ui/ui_metrics.hpp"

namespace {

constexpr int kBaseWidth = 68;
constexpr int kBaseInset = 8;
constexpr int kBaseGap = 6;
constexpr int kBaseTop = 14;

struct side_bar_item {
    const char* label;
    const char* tooltip;
};

constexpr side_bar_item kItems[] = {
    { "", "PLAYER INFORMATION" },
    { "MAP", "STAR MAP  [M]" },
    { "SCAN", "PROBE SCANNER" },
    { "GRID", "TACTICAL GRID" },
    { "TGT", "TARGET LIST  [F2]" },
    { "DRONES", "DRONE BAY" },
    { "HOLD", "SHIP HOLD" },
    { "PHOTO", "PHOTO MODE  [P]" },
    { "MENU", "SETTINGS  [ESC]" },
};

constexpr int kItemCount = int(sizeof(kItems) / sizeof(kItems[0]));

const Color kBackground { 7, 10, 15, 205 };
const Color kBorder { 0x00, 0xdd, 0xff, 55 };
const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kIdle { 110, 120, 132, 255 };
const Color kText { 210, 222, 235, 255 };
const Color kTile { 10, 14, 20, 215 };
const Color kTileHover { 16, 22, 32, 235 };
const Color kTileDisabled { 32, 38, 48, 180 };

int inset() {
    return ui_scaled(kBaseInset, ui_metrics_current().hud_scale, 4);
}

int gap() {
    return ui_scaled(kBaseGap, ui_metrics_current().hud_scale, 3);
}

int top_offset() {
    return ui_scaled(kBaseTop, ui_metrics_current().hud_scale, 8);
}

}

void draw_player_icon(const Rectangle& rect, Color color) {
    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float r = rect.width;
    DrawCircleV({ cx, cy - r * 0.15f }, r * 0.14f, color);
    DrawCircleSector({ cx, cy + r * 0.24f }, r * 0.29f, 180.0f, 360.0f,
                     28, color);
}

side_bar_action side_bar::action_for(int index) {
    switch (index) {
    case 0: return side_bar_action::player_info;
    case 1: return side_bar_action::map;
    case 2: return side_bar_action::scan;
    case 3: return side_bar_action::grid;
    case 4: return side_bar_action::targets;
    case 5: return side_bar_action::drones;
    case 6: return side_bar_action::hold;
    case 7: return side_bar_action::photo;
    case 8: return side_bar_action::menu;
    default: return side_bar_action::none;
    }
}

int side_bar::width() {
    return ui_scaled(kBaseWidth, ui_metrics_current().hud_scale, 40);
}

Rectangle side_bar::button_rect(int index) {
    const int bar_width = width();
    const int inset_px = inset();
    const float size = float(bar_width - 2 * inset_px);
    const float y = float(top_offset() + index * (int(size) + gap()));
    return { float(inset_px), y, size, size };
}

int side_bar::hovered_button() {
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < kItemCount; i++) {
        if (CheckCollisionPointRec(mouse, button_rect(i))) {
            return i;
        }
    }
    return -1;
}

bool side_bar::contains(int x, int y) {
    const float screen_height = float(GetScreenHeight());
    return CheckCollisionPointRec(
        Vector2 { float(x), float(y) },
        Rectangle { 0.0f, 0.0f, float(width()), screen_height });
}

side_bar_action side_bar::update(bool enabled) {
    if (!enabled) {
        pressed_ = -1;
        return side_bar_action::none;
    }

    const int hover = hovered_button();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_ = hover;
    }
    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return side_bar_action::none;
    }

    const int pressed = pressed_;
    pressed_ = -1;
    if (pressed < 0 || pressed != hover) {
        return side_bar_action::none;
    }
    return action_for(pressed);
}

void side_bar::draw(bool grid_on, bool grid_available, bool targets_on,
                    bool targets_available, bool hold_open,
                    bool hold_available, bool menu_open, bool scan_open,
                    bool scan_available, bool drone_open,
                    bool drone_available, bool player_info_open) const {
    const ui_metrics& m = ui_metrics_current();
    const int bar_width = width();
    const int screen_height = GetScreenHeight();
    const int font_size = ui_scaled(10, m.hud_scale, 8);
    const int tip_font = ui_scaled(12, m.hud_scale, 9);
    const int hover = hovered_button();

    DrawRectangle(0, 0, bar_width, screen_height, kBackground);
    DrawLine(bar_width - 1, 0, bar_width - 1, screen_height, kBorder);

    bool active[kItemCount];
    bool enabled[kItemCount];
    active[0] = player_info_open;
    active[1] = false;
    active[2] = scan_open;
    active[3] = grid_on && grid_available;
    active[4] = targets_on && targets_available;
    active[5] = drone_open;
    active[6] = hold_open;
    active[7] = false;
    active[8] = menu_open;
    enabled[0] = true;
    enabled[1] = true;
    enabled[2] = scan_available;
    enabled[3] = grid_available;
    enabled[4] = targets_available;
    enabled[5] = drone_available;
    enabled[6] = hold_available;
    enabled[7] = true;
    enabled[8] = true;

    for (int i = 0; i < kItemCount; i++) {
        const Rectangle rect = button_rect(i);
        const bool is_hovered = enabled[i] && hover == i;
        Color fill = kTile;
        if (!enabled[i]) {
            fill = kTileDisabled;
        } else if (is_hovered) {
            fill = kTileHover;
        }
        DrawRectangleRec(rect, fill);
        Color border = kBorder;
        if (active[i]) {
            border = Color { 0x00, 0xdd, 0xff, 180 };
        } else if (is_hovered) {
            border = Color { 0x00, 0xdd, 0xff, 130 };
        }
        DrawRectangleLinesEx(rect, 1.0f, border);

        const Color text_color = !enabled[i]
            ? Color { 78, 86, 98, 255 }
            : (active[i] || is_hovered ? kAccent : kText);
        if (i == 0) {
            draw_player_icon(rect, text_color);
        } else {
            const char* label = kItems[i].label;
            const int text_width = MeasureText(label, font_size);
            DrawText(label,
                     int(rect.x + (rect.width - text_width) * 0.5f),
                     int(rect.y + (rect.height - font_size) * 0.5f),
                     font_size, text_color);
        }
    }

    if (hover < 0 || !enabled[hover]) {
        return;
    }
    const Rectangle rect = button_rect(hover);
    const char* tip = kItems[hover].tooltip;
    const int padding_x = ui_scaled(8, m.hud_scale, 4);
    const int padding_y = ui_scaled(5, m.hud_scale, 3);
    const int tip_width = MeasureText(tip, tip_font) + padding_x * 2;
    const int tip_height = tip_font + padding_y * 2;
    const int tip_x = bar_width + ui_scaled(8, m.hud_scale, 4);
    const int tip_y = int(rect.y + (rect.height - tip_height) * 0.5f);
    DrawRectangle(tip_x, tip_y, tip_width, tip_height,
                  Color { 10, 14, 20, 235 });
    DrawRectangleLinesEx(
        Rectangle { float(tip_x), float(tip_y), float(tip_width),
                    float(tip_height) },
        1.0f, Color { 0x00, 0xdd, 0xff, 90 });
    DrawText(tip, tip_x + padding_x, tip_y + padding_y, tip_font, kText);
}
