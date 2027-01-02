#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "ui/ship_brackets.hpp"
#include "camera.hpp"
#include "object/asteroid_field.hpp"
#include "object/drone.hpp"
#include "object/relic_container.hpp"
#include "object/wreck.hpp"
#include "ship/ship.hpp"
#include "ui/asteroid_glyph.hpp"
#include "ui/relation_style.hpp"
#include "ui/sdf_shape.hpp"
#include "ui/ship_glyph.hpp"
#include "utils/screen_projection.hpp"

namespace {

constexpr float kHalfSize = 8.0f;
constexpr float kArm = 4.0f;
constexpr float kThickness = 1.2f;
constexpr float kGlyphScale = 1.3f;
constexpr float kPickRadius = 9.0f;
constexpr float kOwnedMarkerPixelRadius = 9.0f;
constexpr float kOwnedCornerHalf = 5.0f;
constexpr float kOwnedCornerArm = 3.0f;

const Color kShadow { 0, 0, 0, 110 };
const Color kGlyphBackdrop { 6, 12, 20, 140 };
const Color kGlyphShadow { 0, 0, 0, 180 };
const Color kLockRing { 0x00, 0xdd, 0xff, 235 };
const Color kLockedRing { 235, 244, 255, 220 };
constexpr float kRingRadius = kHalfSize + 5.0f;
constexpr float kRingHalfWidth = 0.7f;

void draw_corners_sized(Vector2 center, float half, float arm,
                        Color color) {
    const float left = center.x - half;
    const float right = center.x + half;
    const float top = center.y - half;
    const float bottom = center.y + half;

    DrawLineEx({ left, top }, { left + arm, top }, kThickness, color);
    DrawLineEx({ left, top }, { left, top + arm }, kThickness, color);

    DrawLineEx({ right - arm, top }, { right, top }, kThickness, color);
    DrawLineEx({ right, top }, { right, top + arm }, kThickness, color);

    DrawLineEx({ left, bottom - arm }, { left, bottom }, kThickness, color);
    DrawLineEx({ left, bottom }, { left + arm, bottom }, kThickness, color);

    DrawLineEx({ right, bottom - arm }, { right, bottom }, kThickness, color);
    DrawLineEx({ right - arm, bottom }, { right, bottom }, kThickness, color);
}

void draw_corners(Vector2 center, Color color) {
    draw_corners_sized(center, kHalfSize, kArm, color);
}

bool owned_marker_visible(const camera_3d& camera, int height,
                          float distance, float radius) {
    if (distance <= 1e-3f || radius <= 0.0f || camera.fovy() <= 0.0f) {
        return false;
    }
    const float half_fov =
        tanf(camera.fovy() * 0.5f * DEG2RAD);
    const float pixels_per_unit =
        (float(height) * 0.5f) / (distance * half_fov);
    return radius * pixels_per_unit < kOwnedMarkerPixelRadius;
}

void draw_own_ship_marker(Vector2 center, ship_size size) {
    Color ink = relation_color(ship_relation::friendly);
    ink.a = 245;
    sdf_shape::draw_disc(center, 8.5f, kGlyphBackdrop);
    sdf_shape::draw_ring(center, 10.0f, 11.0f, 0.0f, 360.0f, ink);
    draw_ship_glyph({ center.x + 1.0f, center.y + 1.0f }, size,
                    kGlyphScale, kGlyphShadow);
    draw_ship_glyph(center, size, kGlyphScale, ink);
    const char* label = "YOU";
    const int font = 10;
    const int text_width = MeasureText(label, font);
    const int x = int(center.x) - text_width / 2;
    const int y = int(center.y) + 15;
    DrawText(label, x + 1, y + 1, font, kGlyphShadow);
    DrawText(label, x, y, font, ink);
}

void draw_drone_marker(Vector2 center, bool mining) {
    const Color ink = mining
        ? Color { 120, 255, 180, 240 }
        : Color { 150, 210, 255, 240 };
    Color frame = ink;
    frame.a = 175;
    draw_corners_sized({ center.x + 1.0f, center.y + 1.0f },
                       kOwnedCornerHalf, kOwnedCornerArm, kShadow);
    draw_corners_sized(center, kOwnedCornerHalf, kOwnedCornerArm, frame);
    sdf_shape::draw_disc(center, 4.0f, kGlyphBackdrop);
    DrawPoly(center, 4, 3.0f, 45.0f, ink);
}

void draw_glyph(Vector2 center, ship_size size, Color ink) {
    sdf_shape::draw_disc(center, 7.5f, kGlyphBackdrop);
    draw_ship_glyph({ center.x + 1.0f, center.y + 1.0f }, size, kGlyphScale,
                    kGlyphShadow);
    draw_ship_glyph(center, size, kGlyphScale, ink);
}

void draw_asteroid_icon(Vector2 center, ore_kind ore) {
    const Color ink = ore == ore_kind::iron
        ? Color { 204, 160, 112, 235 }
        : Color { 140, 204, 255, 235 };
    sdf_shape::draw_disc(center, 7.5f, kGlyphBackdrop);
    draw_asteroid_glyph({ center.x + 1.0f, center.y + 1.0f }, kGlyphScale,
                        kGlyphShadow);
    draw_asteroid_glyph(center, kGlyphScale, ink);
}

void draw_lock_ring(Vector2 center, float progress, bool locked) {
    if (locked) {
        sdf_shape::draw_ring(
            center, kRingRadius - kRingHalfWidth,
            kRingRadius + kRingHalfWidth, 0.0f, 360.0f, kLockedRing);
        return;
    }

    sdf_shape::draw_ring(
        center, kRingRadius - kRingHalfWidth,
        kRingRadius + kRingHalfWidth, 0.0f, 360.0f,
        Fade(kLockRing, 0.22f));
    const float sweep = 360.0f * Clamp(progress, 0.0f, 1.0f);
    sdf_shape::draw_ring(
        center, kRingRadius - kRingHalfWidth,
        kRingRadius + kRingHalfWidth, -90.0f, -90.0f + sweep, kLockRing);
}

}

void ship_brackets::draw(const camera_3d& camera, int width, int height,
                         const std::vector<ship*>& ships,
                         const std::vector<asteroid_rock*>& asteroids,
                         const std::vector<wreck*>& wrecks,
                         const std::vector<relic_container*>& containers,
                         const targetable* target, const ship* player) const {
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

    for (const asteroid_rock* candidate : asteroids) {
        if (!candidate || candidate->destroyed() || candidate == target) {
            continue;
        }

        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->aim_point(), &screen)) {
            continue;
        }

        const Color ink = candidate->ore == ore_kind::iron
            ? Color { 204, 160, 112, 235 }
            : Color { 140, 204, 255, 235 };
        Color frame = ink;
        frame.a = 165;

        draw_corners({ screen.x + 1.0f, screen.y + 1.0f }, kShadow);
        draw_corners(screen, frame);
        draw_asteroid_icon(screen, candidate->ore);
        if (player != nullptr) {
            if (player->is_locking(candidate)) {
                draw_lock_ring(screen, player->lock_progress(candidate), false);
            } else if (player->is_locked(candidate)) {
                draw_lock_ring(screen, 1.0f, true);
            }
        }
    }

    for (const wreck* candidate : wrecks) {
        if (!candidate || candidate->destroyed() || candidate == target) {
            continue;
        }
        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->aim_point(), &screen)) {
            continue;
        }
        const Color ink { 255, 178, 96, 235 };
        Color frame = ink;
        frame.a = 165;
        draw_corners({ screen.x + 1.0f, screen.y + 1.0f }, kShadow);
        draw_corners(screen, frame);
        sdf_shape::draw_disc(screen, 7.5f, kGlyphBackdrop);
        DrawRectangle(int(screen.x) - 4, int(screen.y) - 3, 8, 6, ink);
    }

    for (const relic_container* candidate : containers) {
        if (!candidate || candidate->destroyed() || candidate == target) {
            continue;
        }
        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->aim_point(), &screen)) {
            continue;
        }
        const Color ink { 255, 220, 140, 235 };
        Color frame = ink;
        frame.a = 165;
        draw_corners({ screen.x + 1.0f, screen.y + 1.0f }, kShadow);
        draw_corners(screen, frame);
        sdf_shape::draw_disc(screen, 7.5f, kGlyphBackdrop);
        DrawRectangleLinesEx(
            { screen.x - 4.0f, screen.y - 4.0f, 8.0f, 8.0f }, 1.5f, ink);
        DrawLineEx({ screen.x - 4.0f, screen.y }, { screen.x + 4.0f, screen.y },
                   1.0f, ink);
    }
}

void ship_brackets::draw_owned(const camera_3d& camera, int width, int height,
                               const ship* player,
                               const std::vector<drone*>& drones) const {
    if (player && !player->destroyed()) {
        Vector2 screen;
        if (screen_projection::project(
                camera, width, height, player->aim_point(), &screen)) {
            const float distance = Vector3Distance(
                camera.position(), player->aim_point());
            const float radius = player->ship_class().length * 0.5f;
            if (owned_marker_visible(camera, height, distance, radius)) {
                draw_own_ship_marker(screen, player->ship_class().size);
            }
        }
    }
    for (const drone* candidate : drones) {
        if (!candidate || candidate->destroyed() || candidate->docked()) {
            continue;
        }
        if (player && candidate->owner() != player) {
            continue;
        }
        Vector2 screen;
        if (!screen_projection::project(
                camera, width, height, candidate->position(), &screen)) {
            continue;
        }
        const float distance = Vector3Distance(
            camera.position(), candidate->position());
        const float radius = candidate->def().model_length * 0.5f;
        if (owned_marker_visible(camera, height, distance, radius)) {
            draw_drone_marker(screen,
                              candidate->def().role == drone_role::mining);
        }
    }
}

namespace {

template<typename T>
T* pick_bracket_target(const camera_3d& camera, int width, int height,
                       const std::vector<T*>& candidates,
                       const targetable* target, Vector2 point) {
    T* best = nullptr;
    float best_screen_distance = kPickRadius;
    float best_camera_distance = 0.0f;

    for (T* candidate : candidates) {
        if (!candidate || candidate->destroyed()
            || static_cast<const targetable*>(candidate) == target) {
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
        const bool closer_on_screen =
            screen_distance < best_screen_distance - 0.01f;
        const bool same_on_screen =
            fabsf(screen_distance - best_screen_distance) <= 0.01f;

        if (!best || closer_on_screen
            || (same_on_screen && camera_distance < best_camera_distance)) {
            best = candidate;
            best_screen_distance = screen_distance;
            best_camera_distance = camera_distance;
        }
    }

    return best;
}

}

ship* ship_brackets::pick(const camera_3d& camera, int width, int height,
                          const std::vector<ship*>& ships,
                          const ship* target, Vector2 point) const {
    return pick_bracket_target(camera, width, height, ships,
                               static_cast<const targetable*>(target), point);
}

asteroid_rock* ship_brackets::pick_asteroid(
    const camera_3d& camera, int width, int height,
    const std::vector<asteroid_rock*>& asteroids,
    const targetable* target, Vector2 point) const {
    return pick_bracket_target(camera, width, height, asteroids,
                               target, point);
}

wreck* ship_brackets::pick_wreck(
    const camera_3d& camera, int width, int height,
    const std::vector<wreck*>& wrecks,
    const targetable* target, Vector2 point) const {
    return pick_bracket_target(camera, width, height, wrecks,
                               target, point);
}

relic_container* ship_brackets::pick_container(
    const camera_3d& camera, int width, int height,
    const std::vector<relic_container*>& containers,
    const targetable* target, Vector2 point) const {
    return pick_bracket_target(camera, width, height, containers,
                               target, point);
}
