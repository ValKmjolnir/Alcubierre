#include "ui/death_dialog.hpp"

#include <algorithm>
#include <cstdio>

#include "ui/ui_metrics.hpp"

namespace {

constexpr int kPanelWidth = 420;
constexpr int kPanelHeight = 168;
constexpr int kButtonWidth = 170;
constexpr int kButtonHeight = 34;
constexpr int kButtonGap = 20;

const Color kOverlay { 0, 0, 0, 176 };
const Color kBackground { 10, 14, 20, 245 };
const Color kBorder { 0, 221, 255, 130 };
const Color kButton { 12, 18, 26, 240 };
const Color kButtonHover { 0, 221, 255, 60 };
const Color kText { 220, 232, 245, 255 };
const Color kWarn { 255, 120, 100, 255 };

void draw_button(const Rectangle& rect, const char* label, bool hot) {
    DrawRectangleRec(rect, hot ? kButtonHover : kButton);
    DrawRectangleLinesEx(rect, 1.0f, hot ? WHITE : kBorder);
    const int font = 14;
    const int width = MeasureText(label, font);
    DrawText(label,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font) * 0.5f),
             font, hot ? WHITE : kText);
}

}

void death_dialog::open() {
    visible_ = true;
    pressed_ = -1;
}

void death_dialog::close() {
    visible_ = false;
    pressed_ = -1;
}

void death_dialog::set_respawn_station(const char* name) {
    respawn_station_ = name ? name : "";
}

Rectangle death_dialog::button_rect(int width, int height, int index) const {
    const float s = ui_metrics_current().hud_scale;
    const float panel_width = float(ui_scaled(kPanelWidth, s));
    const float panel_height = float(ui_scaled(kPanelHeight, s));
    const float button_width = float(ui_scaled(kButtonWidth, s));
    const float button_height = float(ui_scaled(kButtonHeight, s));
    const float gap = float(ui_scaled(kButtonGap, s));
    const float panel_x = (float(width) - panel_width) * 0.5f;
    const float panel_y = (float(height) - panel_height) * 0.5f;
    const float total = button_width * 2.0f + gap;
    const float left = panel_x + (panel_width - total) * 0.5f;
    return {
        left + float(index) * (button_width + gap),
        panel_y + panel_height - button_height - float(ui_scaled(22, s)),
        button_width,
        button_height
    };
}

death_dialog_action death_dialog::update() {
    if (!visible_) {
        return death_dialog_action::none;
    }
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const Vector2 mouse = GetMousePosition();
    const Rectangle respawn = button_rect(width, height, 0);
    const Rectangle quit = button_rect(width, height, 1);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, respawn)) {
            pressed_ = 0;
        } else if (CheckCollisionPointRec(mouse, quit)) {
            pressed_ = 1;
        } else {
            pressed_ = -1;
        }
        return death_dialog_action::none;
    }
    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON) || pressed_ < 0) {
        return death_dialog_action::none;
    }
    const int pressed = pressed_;
    pressed_ = -1;
    if (pressed == 0 && CheckCollisionPointRec(mouse, respawn)) {
        close();
        return death_dialog_action::respawn;
    }
    if (pressed == 1 && CheckCollisionPointRec(mouse, quit)) {
        close();
        return death_dialog_action::quit_to_title;
    }
    return death_dialog_action::none;
}

void death_dialog::draw(int width, int height) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const float panel_width = float(ui_scaled(kPanelWidth, s));
    const float panel_height = float(ui_scaled(kPanelHeight, s));
    const Rectangle panel {
        (float(width) - panel_width) * 0.5f,
        (float(height) - panel_height) * 0.5f,
        panel_width,
        panel_height
    };
    DrawRectangle(0, 0, width, height, kOverlay);
    DrawRectangleRec(panel, kBackground);
    DrawRectangleLinesEx(panel, 1.0f, kBorder);

    const int title_font = ui_scaled(20, s, 14);
    const int body_font = ui_scaled(13, s, 10);
    const char* title = "CAPSULE DESTROYED";
    DrawText(title,
             int(panel.x + (panel.width - MeasureText(title, title_font)) * 0.5f),
             int(panel.y + float(ui_scaled(28, s))),
             title_font, kWarn);
    char body[128];
    snprintf(body, sizeof(body), "Respawn at %s?",
             respawn_station_.empty() ? "your clone station"
                                      : respawn_station_.c_str());
    DrawText(body,
             int(panel.x + (panel.width - MeasureText(body, body_font)) * 0.5f),
             int(panel.y + float(ui_scaled(76, s))),
             body_font, kText);

    const Vector2 mouse = GetMousePosition();
    const Rectangle respawn = button_rect(width, height, 0);
    const Rectangle quit = button_rect(width, height, 1);
    draw_button(respawn, "RESPAWN", CheckCollisionPointRec(mouse, respawn));
    draw_button(quit, "QUIT TO TITLE", CheckCollisionPointRec(mouse, quit));
}
