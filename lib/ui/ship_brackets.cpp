#include <raylib.h>
#include <raymath.h>

#include "ui/ship_brackets.hpp"
#include "camera.hpp"
#include "ship/ship.hpp"
#include "ui/relation_style.hpp"
#include "utils/screen_projection.hpp"

namespace {

constexpr float kHalfSize = 8.0f;
constexpr float kArm = 4.0f;
constexpr float kThickness = 1.2f;
constexpr float kGlyphScale = 1.3f;
constexpr float kPickRadius = 9.0f;

const Color kShadow { 0, 0, 0, 110 };
const Color kGlyphBackdrop { 6, 12, 20, 140 };
const Color kGlyphShadow { 0, 0, 0, 180 };
const Color kLockRing { 0x00, 0xdd, 0xff, 235 };
const Color kLockedRing { 235, 244, 255, 220 };
constexpr float kRingRadius = kHalfSize + 5.0f;
constexpr float kRingHalfWidth = 0.7f;
constexpr int kRingSegments = 48;

void draw_corners(Vector2 center, Color color) {
    const float left = center.x - kHalfSize;
    const float right = center.x + kHalfSize;
    const float top = center.y - kHalfSize;
    const float bottom = center.y + kHalfSize;

    DrawLineEx({ left, top }, { left + kArm, top }, kThickness, color);
    DrawLineEx({ left, top }, { left, top + kArm }, kThickness, color);

    DrawLineEx({ right - kArm, top }, { right, top }, kThickness, color);
    DrawLineEx({ right, top }, { right, top + kArm }, kThickness, color);

    DrawLineEx({ left, bottom - kArm }, { left, bottom }, kThickness, color);
    DrawLineEx({ left, bottom }, { left + kArm, bottom }, kThickness, color);

    DrawLineEx({ right, bottom - kArm }, { right, bottom }, kThickness, color);
    DrawLineEx({ right - kArm, bottom }, { right, bottom }, kThickness, color);
}

void fill_polygon(Vector2 center, const Vector2* points, int count, Color color) {
    for (int i = 1; i + 1 < count; i++) {
        DrawTriangle(
            { center.x + points[0].x * kGlyphScale, center.y + points[0].y * kGlyphScale },
            { center.x + points[i].x * kGlyphScale, center.y + points[i].y * kGlyphScale },
            { center.x + points[i + 1].x * kGlyphScale, center.y + points[i + 1].y * kGlyphScale },
            color);
    }
}

void draw_class_glyph(Vector2 center, ship_size size, Color color) {
    switch (size) {
    case ship_size::frigate: {
        const Vector2 points[] = {
            { 0.0f, -4.5f },
            { -3.2f, 3.5f },
            { 3.2f, 3.5f },
        };
        fill_polygon(center, points, 3, color);
        break;
    }
    case ship_size::cruiser: {
        const Vector2 points[] = {
            { 0.0f, -5.0f },
            { -3.5f, 0.0f },
            { 0.0f, 5.0f },
            { 3.5f, 0.0f },
        };
        fill_polygon(center, points, 4, color);
        break;
    }
    case ship_size::battleship: {
        const Vector2 points[] = {
            { -5.0f, 0.0f },
            { -3.5f, 3.0f },
            { 3.5f, 3.0f },
            { 5.0f, 0.0f },
            { 3.5f, -3.0f },
            { -3.5f, -3.0f },
        };
        fill_polygon(center, points, 6, color);
        break;
    }
    case ship_size::titan: {
        const Vector2 points[] = {
            { -5.0f, 1.0f },
            { -3.0f, 4.0f },
            { 3.0f, 4.0f },
            { 5.0f, 1.0f },
            { 2.5f, -4.5f },
            { -2.5f, -4.5f },
        };
        fill_polygon(center, points, 6, color);
        break;
    }
    }
}

void draw_glyph(Vector2 center, ship_size size, Color ink) {
    DrawCircleV(center, 7.5f, kGlyphBackdrop);
    draw_class_glyph({ center.x + 1.0f, center.y + 1.0f }, size, kGlyphShadow);
    draw_class_glyph(center, size, ink);
}

void draw_lock_ring(Vector2 center, float progress, bool locked) {
    if (locked) {
        DrawRing(center, kRingRadius - kRingHalfWidth, kRingRadius + kRingHalfWidth,
                 0.0f, 360.0f, kRingSegments, kLockedRing);
        return;
    }

    DrawRing(center, kRingRadius - kRingHalfWidth, kRingRadius + kRingHalfWidth,
             0.0f, 360.0f, kRingSegments, Fade(kLockRing, 0.22f));
    const float sweep = 360.0f * Clamp(progress, 0.0f, 1.0f);
    DrawRing(center, kRingRadius - kRingHalfWidth, kRingRadius + kRingHalfWidth,
             -90.0f, -90.0f + sweep, kRingSegments, kLockRing);
}

}

void ship_brackets::draw(const camera_3d& camera, int width, int height,
                         const std::vector<ship*>& ships,
                         const ship* target, const ship* player) const {
    for (const ship* candidate : ships) {
        if (!candidate || candidate->destroyed() || candidate == target) {
            continue;
        }

        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->aim_point(), &screen)) {
            continue;
        }

        Color ink = relation_color(candidate->relation());
        ink.a = 235;
        Color frame = ink;
        frame.a = 165;

        draw_corners({ screen.x + 1.0f, screen.y + 1.0f }, kShadow);
        draw_corners(screen, frame);
        draw_glyph(screen, candidate->ship_class().size, ink);
        if (player != nullptr) {
            if (player->is_locking(candidate)) {
                draw_lock_ring(screen, player->lock_progress(candidate), false);
            } else if (player->is_locked(candidate)) {
                draw_lock_ring(screen, 1.0f, true);
            }
        }
    }
}

ship* ship_brackets::pick(const camera_3d& camera, int width, int height,
                          const std::vector<ship*>& ships,
                          const ship* target, Vector2 point) const {
    ship* best = nullptr;
    float best_screen_distance = kPickRadius;
    float best_camera_distance = 0.0f;

    for (ship* candidate : ships) {
        if (!candidate || candidate->destroyed() || candidate == target) {
            continue;
        }

        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->aim_point(), &screen)) {
            continue;
        }

        const float screen_distance = Vector2Distance(point, screen);
        if (screen_distance > kPickRadius) {
            continue;
        }

        const float camera_distance = Vector3Distance(
            camera.position(), candidate->aim_point());
        const bool closer_on_screen = screen_distance < best_screen_distance - 0.01f;
        const bool same_on_screen = fabsf(screen_distance - best_screen_distance) <= 0.01f;

        if (!best || closer_on_screen
            || (same_on_screen && camera_distance < best_camera_distance)) {
            best = candidate;
            best_screen_distance = screen_distance;
            best_camera_distance = camera_distance;
        }
    }

    return best;
}
