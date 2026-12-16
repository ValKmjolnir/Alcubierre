#include "ui/dock_status.hpp"

#include <raymath.h>

namespace {

constexpr int kFontSize = 16;
constexpr float kBottomOffset = 136.0f;
const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kShadow { 0, 0, 0, 160 };

}

void dock_status::draw(int window_width, int window_height, const char* message,
                       float alpha) const {
    const float fade = Clamp(alpha, 0.0f, 1.0f);
    if (!message || fade <= 0.001f) {
        return;
    }

    const int text_width = MeasureText(message, kFontSize);
    const int x = (window_width - text_width) / 2;
    const int y = int(float(window_height) - kBottomOffset);

    DrawText(message, x + 1, y + 1, kFontSize,
             Fade(kShadow, fade));
    DrawText(message, x, y, kFontSize, Fade(kAccent, fade));
}
