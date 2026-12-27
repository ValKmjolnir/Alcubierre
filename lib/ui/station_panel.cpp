#include "ui/station_panel.hpp"
#include "ui/ui_metrics.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace {

constexpr float kPanelWidth = 360.0f;
constexpr float kPanelHeight = 520.0f;
constexpr float kMargin = 24.0f;
constexpr float kPadding = 16.0f;
constexpr float kHeaderHeight = 64.0f;
constexpr float kButtonHeight = 44.0f;
constexpr float kButtonGap = 8.0f;
constexpr float kRowHeight = 24.0f;

const Color kBackground { 10, 14, 20, 220 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
const Color kText { 210, 222, 235, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kShadow { 0, 0, 0, 110 };

void draw_section(const char* title, int x, int y, int font_size) {
    DrawText(title, x, y, font_size, kAccent);
}

void draw_row(const Rectangle& panel, int y, const char* label,
              const char* value, int padding, int label_font, int value_font) {
    DrawText(label, int(panel.x) + padding, y, label_font, kMuted);
    DrawText(value,
             int(panel.x + panel.width) - padding
                 - MeasureText(value, value_font),
             y - 1,
             value_font,
             kText);
}

}

void station_panel::set_visible(bool flag) {
    visible_ = flag;
    if (!flag) {
        pressed_ = -1;
    }
}

void station_panel::set_ship_name(const char* name) {
    ship_name_.clear();
    if (!name) {
        return;
    }
    for (const char* p = name; *p; ++p) {
        ship_name_ += static_cast<char>(
            toupper(static_cast<unsigned char>(*p)));
    }
}

Rectangle station_panel::panel_bounds() const {
    const float s = ui_metrics_current().hud_scale;
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());
    const float margin = ui_scaled(int(kMargin), s);
    const float width = std::min(float(ui_scaled(int(kPanelWidth), s)),
                                 screen_width - 2.0f * margin);
    const float height = std::min(float(ui_scaled(int(kPanelHeight), s)),
                                  screen_height - 2.0f * margin);
    return {
        screen_width - margin - width,
        (screen_height - height) * 0.5f,
        width,
        height
    };
}

Rectangle station_panel::button_bounds(const Rectangle& panel, int index) const {
    const float s = ui_metrics_current().hud_scale;
    const float padding = ui_scaled(int(kPadding), s);
    const float button_height = ui_scaled(int(kButtonHeight), s);
    const float gap = ui_scaled(int(kButtonGap), s);
    const float bottom = panel.y + panel.height - padding - button_height;
    const float row_gap = ui_scaled(6, s, 3);
    if (index >= 4 && index <= 6) {
        const int slot = index - 4;
        const float slot_width =
            (panel.width - 2.0f * padding - row_gap * 2.0f) / 3.0f;
        return {
            panel.x + padding + float(slot) * (slot_width + row_gap),
            bottom,
            slot_width,
            button_height
        };
    }
    const float row_width =
        (panel.width - 2.0f * padding - row_gap * 3.0f) / 4.0f;
    const float y = bottom - row_gap - button_height;
    return {
        panel.x + padding + float(index) * (row_width + row_gap),
        y,
        row_width,
        button_height
    };
}

station_panel_action station_panel::action_for(int index) {
    switch (index) {
    case 0: return station_panel_action::storage;
    case 1: return station_panel_action::hangar;
    case 2: return station_panel_action::market;
    case 3: return station_panel_action::mission;
    case 4: return station_panel_action::skill;
    case 5: return station_panel_action::clone;
    case 6: return station_panel_action::undock;
    default: return station_panel_action::none;
    }
}

bool station_panel::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    if (pressed_ >= 0) {
        return true;
    }
    return CheckCollisionPointRec(GetMousePosition(), panel_bounds());
}

station_panel_action station_panel::update() {
    if (!visible_) {
        return station_panel_action::none;
    }

    const Vector2 mouse = GetMousePosition();
    const Rectangle panel = panel_bounds();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_ = -1;
        for (int i = 0; i < 7; i++) {
            if (CheckCollisionPointRec(mouse, button_bounds(panel, i))) {
                pressed_ = i;
                break;
            }
        }
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return station_panel_action::none;
    }

    const int pressed = pressed_;
    pressed_ = -1;
    if (pressed < 0 || !CheckCollisionPointRec(
            mouse, button_bounds(panel, pressed))) {
        return station_panel_action::none;
    }
    switch (pressed) {
    case 0: return station_panel_action::storage;
    case 1: return station_panel_action::hangar;
    case 2: return station_panel_action::market;
    case 3: return station_panel_action::mission;
    case 4: return station_panel_action::skill;
    case 5: return station_panel_action::clone;
    case 6: return station_panel_action::undock;
    default: return station_panel_action::none;
    }
}

void station_panel::draw(const char* region, const char* system,
                         int aurels, const char* faction,
                         int standing_tenths) const {
    if (!visible_) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    const int padding = ui_scaled(int(kPadding), s);
    const int header_height = ui_scaled(int(kHeaderHeight), s);
    const int row_height = ui_scaled(int(kRowHeight), s);
    const int title_label_font = ui_scaled(11, s, 9);
    const int title_font = ui_scaled(22, s, 14);
    const int section_font = ui_scaled(11, s, 9);
    const int row_label_font = ui_scaled(12, s, 9);
    const int row_value_font = ui_scaled(13, s, 9);

    const Rectangle panel = panel_bounds();
    const int x = int(panel.x);
    const int y = int(panel.y);
    const int width = int(panel.width);
    const int height = int(panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(panel, kBackground);
    DrawRectangle(x, y, width, header_height, kHeaderFill);
    DrawRectangleLinesEx(panel, 1.0f, kBorder);
    DrawRectangle(x, y + header_height - 1, width, 1, kDivider);

    char title[96];
    snprintf(title, sizeof(title), "%s STATION", system ? system : "");
    DrawText("STATION INFORMATION", x + padding,
             y + ui_scaled(14, s), title_label_font, kAccentMuted);
    DrawText(title, x + padding, y + ui_scaled(32, s), title_font,
             kTextBright);

    int top = y + header_height + ui_scaled(16, s);
    const int divider_x = x + padding;
    const int divider_width = width - padding * 2;

    draw_section("LOCATION", divider_x, top, section_font);
    top += ui_scaled(26, s);
    draw_row(panel, top, "REGION", region ? region : "",
             padding, row_label_font, row_value_font);
    top += row_height;
    draw_row(panel, top, "SYSTEM", system ? system : "",
             padding, row_label_font, row_value_font);
    top += row_height;
    draw_row(panel, top, "SITE", "STATION",
             padding, row_label_font, row_value_font);
    top += row_height + ui_scaled(10, s);

    DrawRectangle(divider_x, top, divider_width, 1, kDivider);
    top += ui_scaled(18, s);

    draw_section("DOCKING STATUS", divider_x, top, section_font);
    top += ui_scaled(26, s);
    draw_row(panel, top, "STATUS", "DOCKED",
             padding, row_label_font, row_value_font);
    top += row_height;
    draw_row(panel, top, "BERTH", "BAY 01",
             padding, row_label_font, row_value_font);
    top += row_height;
    draw_row(panel, top, "SHIP",
             ship_name_.empty() ? "UNKNOWN" : ship_name_.c_str(),
             padding, row_label_font, row_value_font);
    top += row_height;
    char aurels_text[32];
    snprintf(aurels_text, sizeof(aurels_text), "%d", aurels);
    draw_row(panel, top, "AURELS", aurels_text,
             padding, row_label_font, row_value_font);
    top += row_height;
    draw_row(panel, top, "FACTION", faction ? faction : "--",
             padding, row_label_font, row_value_font);
    top += row_height;
    char standing_text[32];
    snprintf(standing_text, sizeof(standing_text), "%+.1f",
             standing_tenths / 10.0);
    const Color standing_color = standing_tenths > 0
        ? Color { 120, 255, 180, 255 }
        : standing_tenths < 0
            ? Color { 255, 120, 110, 255 } : kText;
    DrawText("STANDING", int(panel.x) + padding, top, row_label_font,
             kMuted);
    DrawText(standing_text,
             int(panel.x + panel.width) - padding
                 - MeasureText(standing_text, row_value_font),
             top - 1, row_value_font, standing_color);

    const Rectangle storage = button_bounds(panel, 0);
    const int button_divider_y = int(storage.y) - ui_scaled(12, s);
    DrawRectangle(divider_x, button_divider_y, divider_width, 1, kDivider);

    const char* labels[] = {
        "STORAGE", "HANGAR", "MARKET", "MISSIONS",
        "SKILLS", "CLONE", "UNDOCK"
    };
    const int label_size = ui_scaled(13, s, 9);
    for (int i = 0; i < 7; i++) {
        const Rectangle button = button_bounds(panel, i);
        const bool hovered =
            CheckCollisionPointRec(GetMousePosition(), button);
        DrawRectangleRec(button, hovered ? kButtonHover : kButton);
        DrawRectangleLinesEx(button, 1.0f, hovered ? kAccent : kBorder);
        const int label_width = MeasureText(labels[i], label_size);
        DrawText(labels[i],
                 int(button.x + (button.width - label_width) * 0.5f),
                 int(button.y + (button.height - label_size) * 0.5f),
                 label_size,
                 hovered ? WHITE : kTextBright);
    }
}
