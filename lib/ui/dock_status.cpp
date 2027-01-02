#include "ui/dock_status.hpp"

#include <raymath.h>

#include "ui/ship_status.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr int kFontSize = 16;
constexpr int kLineHeight = 22;
constexpr int kDialGap = 28;
const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kShadow { 0, 0, 0, 160 };

}

void dock_status::draw(int window_width, int window_height, const char* message,
                       float alpha, int row) const {
    const float fade = Clamp(alpha, 0.0f, 1.0f);
    if (!message || fade <= 0.001f) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    const int dial_inset = ui_scaled(
        kShipStatusDialSize + kShipStatusDialMargin, s);
    const int gap = ui_scaled(kDialGap, s, 12);
    const int text_width = MeasureText(message, kFontSize);
    const int x = (window_width - text_width) / 2;
    const int y = window_height - dial_inset - gap - row * kLineHeight;

    DrawText(message, x + 1, y + 1, kFontSize,
             Fade(kShadow, fade));
    DrawText(message, x, y, kFontSize, Fade(kAccent, fade));
}
