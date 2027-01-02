#include "ui/warp_status.hpp"

#include <algorithm>

#include "ui/ship_status.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr int kFontSize = 18;
constexpr int kDialGap = 12;
constexpr float kBarWidth = 260.0f;
constexpr float kBarHeight = 2.0f;
constexpr float kBarGap = 10.0f;
const Color kAccent { 0x00, 0xdd, 0xff, 255 };

}

void warp_status::draw(int width, int height, float progress, float alpha) const {
    if (alpha <= 0.001f) {
        return;
    }

    const float fade = std::clamp(alpha, 0.0f, 1.0f);
    const float s = ui_metrics_current().hud_scale;
    const int dial_inset = ui_scaled(
        kShipStatusDialSize + kShipStatusDialMargin, s);
    const int bar_extent = kFontSize + int(kBarGap) + int(kBarHeight);
    const int text_width = MeasureText("WARP DRIVE ACTIVE", kFontSize);
    const int x = (width - text_width) / 2;
    const int y = height - dial_inset - kDialGap - bar_extent;

    DrawText("WARP DRIVE ACTIVE", x + 1, y + 1, kFontSize,
             Color { 0, 0, 0, static_cast<unsigned char>(140.0f * fade) });
    DrawText("WARP DRIVE ACTIVE", x, y, kFontSize,
             Fade(kAccent, fade));

    const float bar_x = (float(width) - kBarWidth) * 0.5f;
    const float bar_y = float(y) + float(kFontSize) + kBarGap;
    DrawRectangle(int(bar_x), int(bar_y), int(kBarWidth), int(kBarHeight),
                  Fade(kAccent, 0.22f * fade));
    DrawRectangle(int(bar_x), int(bar_y),
                  int(kBarWidth * std::clamp(progress, 0.0f, 1.0f)),
                  int(kBarHeight), Fade(kAccent, fade));
}
