#include "ui/widget/checkbox.hpp"

void checkbox::move(int dx, int dy) {
    x += dx;
    y += dy;
}

void checkbox::draw() {
    auto checked = (game_config::singleton().*get)();

    Rectangle rec = { (float)x, (float)y, (float)size, (float)size };

    if (theme_ == ui_theme::title) {
        const bool hovered = CheckCollisionPointRec(GetMousePosition(), rec);
        draw_title_box(rec, true, hovered || mouse_pressed);
        if (checked) {
            int inset = size / 4;
            if (inset < 3) {
                inset = 3;
            }
            DrawRectangle(x + inset, y + inset,
                          size - inset * 2, size - inset * 2,
                          ui_title_style::accent);
        }
        return;
    }

    const char* text = checked? "o" : " ";
    auto final_color = color;
    if (mouse_pressed) {
        final_color = ColorAlpha(color, 0.5f);
    }
    DrawRectangleRounded(rec, 0.5f, 15, final_color);
    DrawText(text, x + size / 2 - MeasureText(text, 20) / 2, y + size / 2 - 10, 20, BLACK);
}

void checkbox::mouse_release_call_back() {
    auto checked = (game_config::singleton().*get)();
    (game_config::singleton().*set)(!checked);
}
