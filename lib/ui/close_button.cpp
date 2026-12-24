#include "ui/close_button.hpp"

#include "ui/ui_metrics.hpp"

namespace {

constexpr int kBaseSize = 20;
constexpr int kBaseMargin = 4;
constexpr Color kText { 200, 212, 226, 255 };
constexpr Color kHoverFill { 0, 221, 255, 50 };

}

Rectangle close_button_rect(const Rectangle& panel) {
    const float s = ui_metrics_current().hud_scale;
    const float size = float(ui_scaled(kBaseSize, s, 10));
    const float margin = float(ui_scaled(kBaseMargin, s, 2));
    return {
        panel.x + panel.width - margin - size,
        panel.y + margin,
        size,
        size
    };
}

bool close_button_hit(const Rectangle& panel, const Vector2& mouse) {
    return CheckCollisionPointRec(mouse, close_button_rect(panel));
}

void draw_close_button(const Rectangle& rect, bool hot) {
    if (hot) {
        DrawRectangleRec(rect, kHoverFill);
    }
    const Color color = hot ? WHITE : kText;
    const float cx = rect.x + rect.width * 0.5f;
    const float cy = rect.y + rect.height * 0.5f;
    const float r = rect.width * 0.28f;
    DrawLineEx({ cx - r, cy - r }, { cx + r, cy + r }, 1.5f, color);
    DrawLineEx({ cx - r, cy + r }, { cx + r, cy - r }, 1.5f, color);
}
