#include "ui/lock_badge.hpp"

#include <raymath.h>

#include <cmath>

#include "ui/sdf_shape.hpp"

namespace {

const Color kBackdrop { 6, 12, 20, 170 };

float clamp01(float value) {
    return Clamp(value, 0.0f, 1.0f);
}

}

void lock_badge::draw(Vector2 center, float radius, float progress, bool locked,
                      Color color) {
    sdf_shape::draw_disc(center, radius, kBackdrop);

    if (locked) {
        sdf_shape::draw_ring(center, radius - 1.0f, radius,
                             0.0f, 360.0f, color);
    } else {
        sdf_shape::draw_ring(center, radius - 1.0f, radius,
                             0.0f, 360.0f, Fade(color, 0.28f));
        sdf_shape::draw_ring(center, radius - 1.0f, radius, -90.0f,
                             -90.0f + 360.0f * clamp01(progress), color);
    }

    const float inner = radius * 0.34f;
    const float outer = radius * 0.78f;
    const float thickness = locked ? 1.5f : 1.1f;
    for (int i = 0; i < 4; i++) {
        const float angle = i * 90.0f * DEG2RAD;
        const Vector2 from {
            center.x + cosf(angle) * inner,
            center.y + sinf(angle) * inner
        };
        const Vector2 to {
            center.x + cosf(angle) * outer,
            center.y + sinf(angle) * outer
        };
        DrawLineEx(from, to, thickness, color);
    }

    const float dot = fmaxf(radius * (locked ? 0.15f : 0.10f), 0.7f);
    sdf_shape::draw_disc(center, dot, locked ? color : Fade(color, 0.55f));
}
