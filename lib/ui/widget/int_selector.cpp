#include "ui/widget/int_selector.hpp"

Rectangle int_selector::arrow_left() const {
    return { float(x), float(y), float(width / 8) - 2.5f, float(height) };
}

Rectangle int_selector::arrow_right() const {
    return { float(x + width / 8 * 7) + 2.5f, float(y), float(width / 8) - 2.5f, float(height) };
}

Rectangle int_selector::middle() const {
    return { float(x + width / 8), float(y), float(width / 8 * 6), float(height) };
}

int int_selector::current_index() const {
    if (!options || !get_value) {
        return -1;
    }
    const int value = (game_config::singleton().*get_value)();
    for (int i = 0; i < option_count; i++) {
        if (options[i].value == value) {
            return i;
        }
    }
    return -1;
}

bool int_selector::is_hovered(int mouse_x, int mouse_y) const {
    const Vector2 pos { float(mouse_x), float(mouse_y) };
    const Rectangle rec { float(x), float(y), float(width), float(height) };
    return CheckCollisionPointRec(pos, rec);
}

void int_selector::mouse_press_call_back() {
    const Vector2 pos = GetMousePosition();
    if (CheckCollisionPointRec(pos, arrow_left())) {
        pressed_side = -1;
    } else if (CheckCollisionPointRec(pos, arrow_right())) {
        pressed_side = 1;
    } else {
        pressed_side = 0;
    }
}

void int_selector::mouse_release_call_back() {
    if (!options || !set_value || pressed_side == 0) {
        pressed_side = 0;
        return;
    }

    const int index = current_index();
    const int next = index + pressed_side;
    pressed_side = 0;

    if (index < 0 || next < 0 || next >= option_count) {
        return;
    }

    (game_config::singleton().*set_value)(options[next].value);
}

void int_selector::move(int dx, int dy) {
    x += dx;
    y += dy;
}

void int_selector::draw_text_centered(const Rectangle& target,
                                      const char* text,
                                      int fontsize,
                                      Color color) {
    const auto middle_pos = target.x + target.width / 2.0f;
    auto string_width = MeasureText(text, fontsize);
    DrawText(text, middle_pos - string_width / 2.0f, target.y + target.height / 2 - 5, fontsize, color);
}

void int_selector::draw() {
    const int index = current_index();

    if (theme_ == ui_theme::title) {
        const Rectangle left = arrow_left();
        const Rectangle right = arrow_right();
        const Rectangle center = middle();
        const bool left_enabled = index > 0;
        const bool right_enabled = index >= 0 && index < option_count - 1;
        const Vector2 mouse = GetMousePosition();

        draw_title_box(left, left_enabled,
                       left_enabled && CheckCollisionPointRec(mouse, left));
        draw_title_box(right, right_enabled,
                       right_enabled && CheckCollisionPointRec(mouse, right));
        draw_title_box(center, true, false);

        draw_text_centered(left, "<", 16,
                           left_enabled ? ui_title_style::text
                                        : ui_title_style::text_dim);
        draw_text_centered(right, ">", 16,
                           right_enabled ? ui_title_style::text
                                         : ui_title_style::text_dim);
        draw_text_centered(center, index >= 0 ? options[index].label : "n/a", 16,
                           index >= 0 ? ui_title_style::text
                                      : ui_title_style::text_dim);
        return;
    }

    Color left_color = color;
    Color right_color = color;
    if (index <= 0) {
        left_color = ColorAlpha(color, 0.3f);
    }
    if (index < 0 || index >= option_count - 1) {
        right_color = ColorAlpha(color, 0.3f);
    }

    const Rectangle left = arrow_left();
    const Rectangle right = arrow_right();
    const Rectangle center = middle();

    DrawRectangleRounded(left, 0.5f, 16, left_color);
    DrawRectangleRounded(right, 0.5f, 16, right_color);
    draw_text_centered(left, "<", 16, GRAY);
    draw_text_centered(right, ">", 16, GRAY);

    const auto middle_color = ColorAlpha(color, 0.3f);
    DrawRectangleRounded(center, 0.5f, 16, middle_color);

    draw_text_centered(center, index >= 0 ? options[index].label : "n/a", 16, GRAY);
}
