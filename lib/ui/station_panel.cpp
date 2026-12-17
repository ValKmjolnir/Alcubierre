#include "ui/station_panel.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace {

constexpr float kPanelWidth = 360.0f;
constexpr float kPanelHeight = 420.0f;
constexpr float kMargin = 24.0f;
constexpr float kPadding = 16.0f;
constexpr float kHeaderHeight = 72.0f;
constexpr float kButtonHeight = 48.0f;
constexpr float kRowHeight = 28.0f;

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

void draw_section(const char* title, int x, int y) {
    DrawText(title, x, y, 11, kAccent);
}

void draw_row(const Rectangle& panel, int y, const char* label,
              const char* value) {
    DrawText(label, int(panel.x) + int(kPadding), y, 12, kMuted);
    const int value_size = 13;
    DrawText(value,
             int(panel.x + panel.width) - int(kPadding)
                 - MeasureText(value, value_size),
             y - 1,
             value_size,
             kText);
}

}

void station_panel::set_visible(bool flag) {
    visible_ = flag;
    if (!flag) {
        pressed_ = 0;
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
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());
    const float width = std::min(kPanelWidth, screen_width - 2.0f * kMargin);
    const float height = std::min(kPanelHeight, screen_height - 2.0f * kMargin);
    return {
        screen_width - kMargin - width,
        (screen_height - height) * 0.5f,
        width,
        height
    };
}

Rectangle station_panel::button_bounds(const Rectangle& panel) const {
    return {
        panel.x + kPadding,
        panel.y + panel.height - kPadding - kButtonHeight,
        panel.width - 2.0f * kPadding,
        kButtonHeight
    };
}

bool station_panel::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    if (pressed_ != 0) {
        return true;
    }
    return CheckCollisionPointRec(GetMousePosition(), panel_bounds());
}

station_panel_action station_panel::update() {
    if (!visible_) {
        return station_panel_action::none;
    }

    const Vector2 mouse = GetMousePosition();
    const Rectangle button = button_bounds(panel_bounds());

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_ = CheckCollisionPointRec(mouse, button) ? 1 : 0;
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return station_panel_action::none;
    }

    const bool released = CheckCollisionPointRec(mouse, button);
    const bool pressed = pressed_ == 1;
    pressed_ = 0;

    return (pressed && released) ? station_panel_action::undock
                                 : station_panel_action::none;
}

void station_panel::draw(const char* region, const char* system) const {
    if (!visible_) {
        return;
    }

    const Rectangle panel = panel_bounds();
    const int x = int(panel.x);
    const int y = int(panel.y);
    const int width = int(panel.width);
    const int height = int(panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(panel, kBackground);
    DrawRectangle(x, y, width, int(kHeaderHeight), kHeaderFill);
    DrawRectangleLinesEx(panel, 1.0f, kBorder);
    DrawRectangle(x, y + int(kHeaderHeight) - 1, width, 1, kDivider);

    char title[96];
    snprintf(title, sizeof(title), "%s STATION", system ? system : "");
    DrawText("STATION INFORMATION", x + int(kPadding), y + 14, 11,
             kAccentMuted);
    DrawText(title, x + int(kPadding), y + 32, 22, kTextBright);

    int top = y + int(kHeaderHeight) + 20;
    const int divider_x = x + int(kPadding);
    const int divider_width = width - int(kPadding * 2.0f);

    draw_section("LOCATION", divider_x, top);
    top += 26;
    draw_row(panel, top, "REGION", region ? region : "");
    top += int(kRowHeight);
    draw_row(panel, top, "SYSTEM", system ? system : "");
    top += int(kRowHeight);
    draw_row(panel, top, "SITE", "STATION");
    top += int(kRowHeight) + 10;

    DrawRectangle(divider_x, top, divider_width, 1, kDivider);
    top += 18;

    draw_section("DOCKING STATUS", divider_x, top);
    top += 26;
    draw_row(panel, top, "STATUS", "DOCKED");
    top += int(kRowHeight);
    draw_row(panel, top, "BERTH", "BAY 01");
    top += int(kRowHeight);
    draw_row(panel, top, "SHIP",
             ship_name_.empty() ? "UNKNOWN" : ship_name_.c_str());

    const Rectangle button = button_bounds(panel);
    const int button_divider_y =
        int(button.y) - int(kPadding * 0.75f);
    DrawRectangle(divider_x, button_divider_y, divider_width, 1, kDivider);

    const bool hovered =
        CheckCollisionPointRec(GetMousePosition(), button);
    DrawRectangleRec(button, hovered ? kButtonHover : kButton);
    DrawRectangleLinesEx(button, 1.0f, hovered ? kAccent : kBorder);

    const char* label = "UNDOCK";
    const int label_size = 16;
    const int label_width = MeasureText(label, label_size);
    DrawText(label,
             int(button.x + (button.width - label_width) * 0.5f),
             int(button.y + (button.height - label_size) * 0.5f),
             label_size,
             hovered ? WHITE : kTextBright);
}
