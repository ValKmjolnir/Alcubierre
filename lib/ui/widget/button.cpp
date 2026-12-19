#include "utils/game_config.hpp"
#include "ui/widget/button.hpp"

void button::move(int dx, int dy) {
    x += dx;
    y += dy;
}

void button::draw() {
    Rectangle rec = { (float)x, (float)y, (float)width, (float)height };

    if (theme_ == ui_theme::title) {
        const bool hovered = CheckCollisionPointRec(GetMousePosition(), rec);
        Color background = ui_title_style::fill;
        if (mouse_pressed) {
            background = ui_title_style::fill_pressed;
        } else if (hovered) {
            background = ui_title_style::fill_hover;
        }
        DrawRectangleRec(rec, background);
        DrawRectangleLinesEx(rec, 1.0f,
                             (hovered || mouse_pressed)
                                 ? ui_title_style::border_active
                                 : ui_title_style::border);

        int font_size = height / 2;
        if (font_size > 20) {
            font_size = 20;
        }
        if (font_size < 11) {
            font_size = 11;
        }
        const int text_width = MeasureText(text.c_str(), font_size);
        DrawText(text.c_str(),
                 int(rec.x + (rec.width - text_width) * 0.5f),
                 int(rec.y + (rec.height - font_size) * 0.5f),
                 font_size,
                 (hovered || mouse_pressed) ? WHITE : ui_title_style::text);
        return;
    }

    auto final_color = color;
    if (mouse_pressed) {
        final_color = ColorAlpha(color, 0.5f);
    }

    DrawRectangleRounded(rec, 0.5f, 15, final_color);
    DrawText(text.c_str(), x + width / 2 - MeasureText(text.c_str(), 20) / 2, y + height / 2 - 10, 20, BLACK);
}

void button::mouse_release_call_back() {
    if (action) {
        action();
        return;
    }
    if (!callback) {
        return;
    }
    if (operation == button_operation::TOGGLE) {
        flag = !flag;
        (game_config::singleton().*callback)(flag);
    } else if (operation == button_operation::SET_TRUE) {
        (game_config::singleton().*callback)(true);
    } else if (operation == button_operation::SET_FALSE) {
        (game_config::singleton().*callback)(false);
    }
}