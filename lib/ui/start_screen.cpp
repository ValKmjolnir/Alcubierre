#include <raylib.h>

#include "ui/start_screen.hpp"
#include "ui/ui_metrics.hpp"
#include "ui/ui_theme.hpp"
#include "window.hpp"

namespace {

constexpr int kButtonWidth = 280;
constexpr int kButtonHeight = 42;
constexpr int kButtonGap = 14;

int clamp_int(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

void draw_centered(const char* text, int screen_width, int y, int font_size, Color color) {
    const int text_width = MeasureText(text, font_size);
    DrawText(text,
             (screen_width - text_width) / 2,
             y,
             font_size,
             color);
}

}

start_screen::start_screen(game_window& window) : window_(window) {}

int start_screen::button_count() const {
    return continue_available_ ? 4 : 3;
}

const char* start_screen::button_label(int index) const {
    if (continue_available_) {
        switch (index) {
        case 0: return "CONTINUE";
        case 1: return "NEW GAME";
        case 2: return "SETTINGS";
        default: return "QUIT";
        }
    }
    switch (index) {
    case 0: return "START GAME";
    case 1: return "SETTINGS";
    default: return "QUIT";
    }
}

start_action start_screen::action_for(int index) const {
    if (continue_available_) {
        switch (index) {
        case 0: return start_action::start;
        case 1: return start_action::new_game;
        case 2: return start_action::settings;
        default: return start_action::quit;
        }
    }
    switch (index) {
    case 0: return start_action::start;
    case 1: return start_action::settings;
    default: return start_action::quit;
    }
}

Rectangle start_screen::button_rect(int index) const {
    const ui_metrics& m = ui_metrics_current();
    const int top = int(window_.height() * 0.52f);
    return {
        float((window_.width() - m.start_button_width) / 2),
        float(top + index * (m.start_button_height + m.start_button_gap)),
        float(m.start_button_width),
        float(m.start_button_height)
    };
}

int start_screen::hit_button(const Vector2& point) const {
    for (int i = 0; i < button_count(); i++) {
        if (CheckCollisionPointRec(point, button_rect(i))) {
            return i;
        }
    }
    return -1;
}

start_action start_screen::update() {
    const Vector2 mouse = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_button_ = hit_button(mouse);
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return start_action::none;
    }

    const int released = hit_button(mouse);
    const int pressed = pressed_button_;
    pressed_button_ = -1;

    if (pressed < 0 || released != pressed) {
        return start_action::none;
    }
    return action_for(pressed);
}

int start_screen::content_top() const {
    const int height = window_.height();
    const int title_size = clamp_int(int(height * 0.09f), 36, 72);
    const int title_y = int(height * 0.26f);
    const int subtitle_size = clamp_int(int(height * 0.024f), 12, 20);
    const int subtitle_y = title_y + title_size + 6;
    const int divider_y = subtitle_y + subtitle_size + 14;
    return divider_y + 13;
}

void start_screen::draw(bool settings_open) const {
    const int width = window_.width();
    const int height = window_.height();

    DrawRectangle(0, 0, width, height, Color { 0, 0, 0, 120 });

    const int title_size = clamp_int(int(height * 0.09f), 36, 72);
    const int title_y = int(height * 0.26f);
    const char* title = "ALCUBIERRE";
    const int title_width = MeasureText(title, title_size);
    DrawText(title,
             (width - title_width) / 2 + 2,
             title_y + 2,
             title_size,
             Color { 0, 0, 0, 170 });
    DrawText(title,
             (width - title_width) / 2,
             title_y,
             title_size,
             Color { 235, 244, 255, 255 });

    const int subtitle_size = clamp_int(int(height * 0.024f), 12, 20);
    const int subtitle_y = title_y + title_size + 6;
    draw_centered("WARP DRIVE", width, subtitle_y, subtitle_size,
                  Color { 0x00, 0xdd, 0xff, 210 });

    const int line_width = clamp_int(width / 5, 180, 360);
    DrawRectangle((width - line_width) / 2,
                  subtitle_y + subtitle_size + 14,
                  line_width,
                  1,
                  Color { 0x00, 0xdd, 0xff, 110 });

    const int label_size = clamp_int(int(height * 0.0225f), 14, 20);
    const Vector2 mouse = GetMousePosition();

    if (!settings_open) {
        for (int i = 0; i < button_count(); i++) {
            const Rectangle rect = button_rect(i);
            const bool hovered = CheckCollisionPointRec(mouse, rect);
            const bool pressed = (pressed_button_ == i);

            Color background = ui_title_style::fill;
            if (pressed) {
                background = ui_title_style::fill_pressed;
            } else if (hovered) {
                background = ui_title_style::fill_hover;
            }

            DrawRectangleRec(rect, background);
            DrawRectangleLinesEx(rect, 1.0f,
                                 (hovered || pressed)
                                     ? ui_title_style::border_active
                                     : ui_title_style::border);

            const char* label = button_label(i);
            const int label_width = MeasureText(label, label_size);
            DrawText(label,
                     int(rect.x + (rect.width - label_width) * 0.5f),
                     int(rect.y + (rect.height - label_size) * 0.5f),
                     label_size,
                     (hovered || pressed) ? WHITE : ui_title_style::text);
        }
    }

    draw_centered(settings_open ? "ESC TO GO BACK" : "LEFT CLICK TO SELECT",
                  width, height - 26, 10, ui_title_style::text_dim);
}
