#pragma once

#include <raylib.h>

enum class ui_theme {
    game,
    title
};

namespace ui_title_style {

constexpr Color fill { 10, 14, 20, 215 };
constexpr Color fill_hover { 16, 22, 32, 230 };
constexpr Color fill_pressed { 24, 32, 44, 235 };
constexpr Color border { 0x00, 0xdd, 0xff, 90 };
constexpr Color border_active { 0x00, 0xdd, 0xff, 220 };
constexpr Color border_disabled { 0x00, 0xdd, 0xff, 45 };
constexpr Color accent { 0x00, 0xdd, 0xff, 210 };
constexpr Color text { 200, 210, 220, 255 };
constexpr Color text_dim { 110, 120, 132, 255 };

}

void draw_title_box(const Rectangle& rect, bool enabled, bool hovered);
