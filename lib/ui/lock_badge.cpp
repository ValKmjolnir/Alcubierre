#include "ui/lock_badge.hpp"

#include <raymath.h>

namespace {

constexpr int kRingSegments = 24;
constexpr int kShackleSegments = 12;
const Color kBackdrop { 6, 12, 20, 170 };

float clamp01(float value) {
    return Clamp(value, 0.0f, 1.0f);
}

}

void lock_badge::draw(Vector2 center, float radius, float progress, bool locked,
                      Color color) {
    DrawCircleV(center, radius, kBackdrop);

    if (locked) {
        DrawRing(center, radius - 1.0f, radius, 0.0f, 360.0f,
                 kRingSegments, color);
    } else {
        DrawRing(center, radius - 1.0f, radius, 0.0f, 360.0f,
                 kRingSegments, Fade(color, 0.28f));
        DrawRing(center, radius - 1.0f, radius, -90.0f,
                 -90.0f + 360.0f * clamp01(progress), kRingSegments, color);
    }

    const float body_width = radius * 1.25f;
    const float body_height = radius * 0.76f;
    const float body_top = center.y - radius * 0.06f;
    const Rectangle body {
        center.x - body_width * 0.5f, body_top, body_width, body_height
    };

    if (locked) {
        DrawRectangleRec(body, color);
        const Vector2 keyhole { center.x, body_top + body_height * 0.5f };
        DrawCircleV(keyhole, fmaxf(radius * 0.12f, 0.8f), kBackdrop);
    } else {
        DrawRectangleLinesEx(body, 1.0f, color);
    }

    const float shackle_radius = body_width * 0.28f;
    const Vector2 shackle_center { center.x, body_top };
    if (locked) {
        DrawRing(shackle_center, shackle_radius - 1.0f, shackle_radius,
                 180.0f, 360.0f, kShackleSegments, color);
    } else {
        DrawRing(shackle_center, shackle_radius - 1.0f, shackle_radius,
                 205.0f, 335.0f, kShackleSegments, color);
    }
}
