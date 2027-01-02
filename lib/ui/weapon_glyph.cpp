#include "ui/weapon_glyph.hpp"

#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>

#include "combat/weapon_def.hpp"
#include "ui/sdf_shape.hpp"

namespace {

void draw_turret(Vector2 center, float scale, const weapon_def& def,
                 Color color) {
    const float body_width = scale * 1.55f;
    const float body_height = scale * 0.55f;
    const float body_x = center.x - body_width * 0.5f;
    const float body_y = center.y + scale * 0.30f;
    DrawRectangleRec(
        { body_x, body_y, body_width, body_height }, color);
    sdf_shape::draw_disc(
        { center.x, body_y + 0.1f * scale }, scale * 0.48f, color);

    const int barrels = std::clamp(def.barrel_count, 1, 4);
    const float length = scale
        * std::clamp(def.barrel_length / 3.0f, 0.75f, 1.35f);
    const float thickness = std::max(1.0f, scale * 0.24f);
    const float spread = scale * 0.30f;
    for (int i = 0; i < barrels; i++) {
        const float t = barrels > 1
            ? float(i) / float(barrels - 1) * 2.0f - 1.0f
            : 0.0f;
        const float x = center.x + t * spread;
        DrawRectangleRec(
            { x - thickness * 0.5f,
              body_y - length,
              thickness,
              length + scale * 0.2f },
            color);
    }
}

void draw_beam(Vector2 center, float scale, const weapon_def& def,
               Color color) {
    const Vector2 start {
        center.x - scale * 0.85f,
        center.y + scale * 0.75f
    };
    const Vector2 tip {
        center.x + scale * 0.45f,
        center.y - scale * 0.45f
    };
    const float thickness = std::clamp(
        scale * (0.30f + def.beam_width * 0.16f),
        1.2f, scale * 0.62f);
    DrawLineEx(start, tip, thickness, color);
    sdf_shape::draw_disc(start, thickness * 0.85f, color);

    const float ray = scale * 0.42f;
    const Vector2 dirs[] = {
        { -0.32f, -0.95f },
        { 0.95f, 0.18f },
    };
    for (const Vector2& dir : dirs) {
        const Vector2 normal = Vector2Normalize(Vector2 { dir.y, -dir.x });
        const Vector2 end_a = Vector2Add(
            tip, Vector2Scale(dir, ray));
        const Vector2 end_b = Vector2Add(
            tip, Vector2Scale(normal, ray));
        DrawLineEx(tip, end_a, 1.0f, color);
        DrawLineEx(tip, end_b, 1.0f, color);
    }
    sdf_shape::draw_disc(tip, std::max(1.0f, thickness * 0.55f), color);
}

void draw_defensive(Vector2 center, float scale, Color color) {
    const float radius = scale * 0.92f;
    const float thickness = std::max(1.2f, scale * 0.20f);
    sdf_shape::draw_ring(center, radius - thickness, radius,
                         0.0f, 360.0f, color);
    const float tick = scale * 0.72f;
    DrawLineEx(
        { center.x - tick, center.y },
        { center.x + tick, center.y }, 1.2f, color);
    DrawLineEx(
        { center.x, center.y - tick },
        { center.x, center.y + tick }, 1.2f, color);
    sdf_shape::draw_disc(center, std::max(1.0f, scale * 0.22f), color);
}

void draw_support(Vector2 center, float scale, Color color) {
    const float thickness = std::max(2.0f, scale * 0.46f);
    const float length = scale * 1.55f;
    DrawRectangleRec(
        { center.x - length * 0.5f,
          center.y - thickness * 0.5f,
          length,
          thickness },
        color);
    DrawRectangleRec(
        { center.x - thickness * 0.5f,
          center.y - length * 0.5f,
          thickness,
          length },
        color);
}

void draw_mining(Vector2 center, float scale, Color color) {
    const float radius = scale * 0.95f;
    DrawPoly(center, 4, radius, 0.0f, color);
    DrawLineEx(
        { center.x - scale * 1.0f, center.y - scale * 0.85f },
        { center.x - scale * 0.35f, center.y - scale * 0.35f },
        std::max(1.2f, scale * 0.18f), color);
    sdf_shape::draw_disc(
        { center.x - scale * 1.0f, center.y - scale * 0.85f },
        std::max(1.0f, scale * 0.18f), color);
}

}

void draw_weapon_glyph(Vector2 center, float scale, const weapon_def& def,
                       Color color) {
    if (scale <= 0.0f) {
        return;
    }
    switch (def.category) {
    case weapon_category::mining:
        draw_mining(center, scale, color);
        return;
    case weapon_category::support:
        draw_support(center, scale, color);
        return;
    case weapon_category::defensive:
        draw_defensive(center, scale, color);
        return;
    case weapon_category::offensive:
        if (def.delivery == weapon_delivery::beam) {
            draw_beam(center, scale, def, color);
        } else {
            draw_turret(center, scale, def, color);
        }
        return;
    }
}
