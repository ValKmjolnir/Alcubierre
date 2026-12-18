#include <raylib.h>
#include <raymath.h>
#include <cstdio>

#include "ui/widget/slider.hpp"
#include "ui/ui_metrics.hpp"

void slider::move(int dx, int dy) {
    x += dx;
    y += dy;
}

void slider::draw() {
    int real_value = (game_config::singleton().*get)();
    ratio = (real_value - min_value) * 1.0 / (max_value - min_value);

    char ratio_buff[32];
    snprintf(ratio_buff, 31, "%d", int(ratio * (max_value - min_value) + min_value));

    const float scale = ui_metrics_current().menu_scale;
    const int font_size = ui_scaled(16, scale, 11);
    const int text_gap = ui_scaled(6, scale, 3);
    const int text_width = MeasureText(ratio_buff, font_size);

    const float button_size = height / 2;
    const float track_width = float(width - text_width - text_gap);
    const float value_related_width = track_width - button_size;
    DrawLine(x, y + button_size, x + track_width, y + button_size, GRAY);

    if (mouse_pressed) {
        auto pos = GetMousePosition();
        ratio = (pos.x - x) / value_related_width;
        ratio = Clamp(ratio, 0.0f, 1.0f);
    }

    Rectangle rec = {
        x + value_related_width * ratio,
        y + button_size / 2,
        button_size,
        button_size
    };

    if (mouse_pressed) {
        Rectangle rec_edge = {
            static_cast<float>(x - 1),
            static_cast<float>(y - 1),
            static_cast<float>(width + 1),
            static_cast<float>(height + 1)
        };
        DrawRectangleRoundedLines(rec_edge, 0.5f, 32, WHITE);
    }
    DrawRectangleRounded(rec, 0.5f, 15, color);

    DrawText(ratio_buff, x + width - text_width,
             y + (height - font_size) / 2, font_size, WHITE);
}

void slider::mouse_release_call_back() {
    int real_value = static_cast<int>(ratio * (max_value - min_value) + min_value);
    (game_config::singleton().*set)(real_value);
}