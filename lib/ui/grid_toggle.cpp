#include <raylib.h>

#include "ui/grid_toggle.hpp"
#include "ui/ui_metrics.hpp"
#include "utils/game_config.hpp"

namespace {

constexpr float kSize = 64.0f;
constexpr float kGap = 8.0f;

const Color kOn { 0x00, 0xdd, 0xff, 255 };
const Color kOff { 110, 120, 132, 255 };

}

Rectangle grid_toggle::button_rect(const Rectangle& status_bounds) const {
    const ui_metrics& m = ui_metrics_current();
    const float size = float(ui_scaled(int(kSize), m.hud_scale));
    const float gap = float(ui_scaled(int(kGap), m.hud_scale));
    return { status_bounds.x - gap - size, status_bounds.y, size, size };
}

bool grid_toggle::contains(const Rectangle& status_bounds, int x, int y) const {
    return CheckCollisionPointRec(
        Vector2 { float(x), float(y) }, button_rect(status_bounds));
}

void grid_toggle::draw(const Rectangle& status_bounds) const {
    const ui_metrics& m = ui_metrics_current();
    const int title_font = ui_scaled(11, m.hud_scale, 9);
    const int state_font = ui_scaled(14, m.hud_scale, 10);
    const Rectangle rect = button_rect(status_bounds);
    const bool enabled = game_config::singleton().get_enable_grid_draw();
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), rect);
    const Color accent = enabled ? kOn : kOff;

    DrawRectangleRec(rect, hovered ? Color { 16, 22, 32, 230 } : Color { 10, 14, 20, 205 });
    DrawRectangleLinesEx(rect, 1.0f,
                         enabled ? Color { 0x00, 0xdd, 0xff, 180 } : Color { 0x00, 0xdd, 0xff, 60 });

    const char* title = "GRID";
    const char* state = enabled ? "ON" : "OFF";

    const int title_width = MeasureText(title, title_font);
    DrawText(title,
             int(rect.x + (rect.width - title_width) * 0.5f),
             int(rect.y + rect.height * 0.20f),
             title_font,
             accent);

    const int state_width = MeasureText(state, state_font);
    DrawText(state,
             int(rect.x + (rect.width - state_width) * 0.5f),
             int(rect.y + rect.height * 0.53f),
             state_font,
             accent);
}
