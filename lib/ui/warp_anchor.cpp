#include <raylib.h>
#include <raymath.h>

#include <cstdio>

#include "ui/warp_anchor.hpp"
#include "camera.hpp"
#include "utils/screen_projection.hpp"
#include "utils/units.hpp"

namespace {

constexpr float kRadius = 10.0f;
constexpr float kThickness = 1.6f;
constexpr float kHitRadius = 14.0f;

const Color kShadow { 0, 0, 0, 160 };

bool anchor_screen_position(const camera_3d& camera, int width, int height,
                            const Vector3& position, Vector2* screen) {
    return screen_projection::project(camera, width, height, position, screen);
}

void draw_diamond(Vector2 center, Color color) {
    DrawLineEx({ center.x, center.y - kRadius },
               { center.x + kRadius, center.y }, kThickness, color);
    DrawLineEx({ center.x + kRadius, center.y },
               { center.x, center.y + kRadius }, kThickness, color);
    DrawLineEx({ center.x, center.y + kRadius },
               { center.x - kRadius, center.y }, kThickness, color);
    DrawLineEx({ center.x - kRadius, center.y },
               { center.x, center.y - kRadius }, kThickness, color);
}

}

warp_anchor::warp_anchor(Vector3 position, const char* name,
                         scene_id destination, Color color,
                         float display_distance_ly)
    : position_(position)
    , name_(name)
    , destination_(destination)
    , color_(color)
    , display_distance_ly_(display_distance_ly) {}

void warp_anchor::draw(const camera_3d& camera, int width, int height,
                       const Vector3& player_position) const {
    Vector2 screen;
    if (!anchor_screen_position(camera, width, height, position_, &screen)) {
        return;
    }

    draw_diamond({ screen.x + 1.0f, screen.y + 1.0f }, kShadow);
    draw_diamond(screen, color_);
    DrawCircleLines(int(screen.x), int(screen.y), 4.0f, color_);
    const Color core {
        static_cast<unsigned char>(color_.r + (255 - color_.r) * 0.8f),
        static_cast<unsigned char>(color_.g + (255 - color_.g) * 0.8f),
        static_cast<unsigned char>(color_.b + (255 - color_.b) * 0.8f),
        color_.a
    };
    DrawCircleV(screen, 1.2f, core);

    const float distance_km = units_to_km(
        Vector3Distance(player_position, position_));
    const double distance_au = double(distance_km) / kKmPerAu;
    const double distance_ly = distance_au / kAuPerLy;

    char label[96];
    if (display_distance_ly_ > 0.0f) {
        snprintf(label, sizeof(label), "%s  %.2f LY", name_,
                 display_distance_ly_);
    } else if (distance_ly >= 0.1) {
        snprintf(label, sizeof(label), "%s  %.2f LY", name_, distance_ly);
    } else if (distance_au >= 10.0) {
        snprintf(label, sizeof(label), "%s  %.1f AU", name_, distance_au);
    } else if (distance_au >= 0.01) {
        snprintf(label, sizeof(label), "%s  %.2f AU", name_, distance_au);
    } else {
        snprintf(label, sizeof(label), "%s  %.1f km", name_, distance_km);
    }

    const int font_size = 12;
    const int text_width = MeasureText(label, font_size);
    const int x = int(screen.x) - text_width / 2;
    const int y = int(screen.y + kRadius + 8.0f);
    DrawText(label, x + 1, y + 1, font_size, kShadow);
    DrawText(label, x, y, font_size, color_);
}

bool warp_anchor::hit_test(const camera_3d& camera, int width, int height,
                           Vector2 point) const {
    Vector2 screen;
    if (!anchor_screen_position(camera, width, height, position_, &screen)) {
        return false;
    }
    return Vector2Distance(point, screen) <= kHitRadius;
}
