#include "ui/ship_glyph.hpp"

namespace {

void fill_polygon(Vector2 center, const Vector2* points, int count, float scale,
                  Color color) {
    for (int i = 1; i + 1 < count; i++) {
        DrawTriangle(
            { center.x + points[0].x * scale, center.y + points[0].y * scale },
            { center.x + points[i].x * scale, center.y + points[i].y * scale },
            { center.x + points[i + 1].x * scale,
              center.y + points[i + 1].y * scale },
            color);
    }
}

}

void draw_ship_glyph(Vector2 center, ship_size size, float scale, Color color) {
    switch (size) {
    case ship_size::capsule: {
        const Vector2 points[] = {
            { 0.0f, -3.0f },
            { -2.0f, 0.0f },
            { 0.0f, 3.0f },
            { 2.0f, 0.0f },
        };
        fill_polygon(center, points, 4, scale, color);
        break;
    }
    case ship_size::frigate: {
        const Vector2 points[] = {
            { 0.0f, -4.5f },
            { -3.2f, 3.5f },
            { 3.2f, 3.5f },
        };
        fill_polygon(center, points, 3, scale, color);
        break;
    }
    case ship_size::destroyer: {
        const Vector2 points[] = {
            { 0.0f, -5.2f },
            { -3.2f, 3.8f },
            { 0.0f, 1.6f },
            { 3.2f, 3.8f },
        };
        fill_polygon(center, points, 4, scale, color);
        break;
    }
    case ship_size::cruiser: {
        const Vector2 points[] = {
            { 0.0f, -5.0f },
            { -3.5f, 0.0f },
            { 0.0f, 5.0f },
            { 3.5f, 0.0f },
        };
        fill_polygon(center, points, 4, scale, color);
        break;
    }
    case ship_size::battlecruiser: {
        const Vector2 points[] = {
            { 0.0f, -5.4f },
            { -4.0f, 0.6f },
            { -2.4f, 3.8f },
            { 0.0f, 2.4f },
            { 2.4f, 3.8f },
            { 4.0f, 0.6f },
        };
        fill_polygon(center, points, 6, scale, color);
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
        fill_polygon(center, points, 6, scale, color);
        break;
    }
    case ship_size::carrier: {
        const Vector2 points[] = {
            { -4.8f, -2.8f },
            { -4.0f, 3.0f },
            { 4.0f, 3.0f },
            { 4.8f, -2.8f },
        };
        fill_polygon(center, points, 4, scale, color);
        break;
    }
    case ship_size::dreadnought: {
        const Vector2 points[] = {
            { 0.0f, -5.4f },
            { -4.2f, -0.8f },
            { -3.0f, 3.8f },
            { 3.0f, 3.8f },
            { 4.2f, -0.8f },
        };
        fill_polygon(center, points, 5, scale, color);
        break;
    }
    case ship_size::supercarrier: {
        const Vector2 points[] = {
            { 0.0f, -4.8f },
            { -5.2f, 0.0f },
            { -4.0f, 3.6f },
            { 4.0f, 3.6f },
            { 5.2f, 0.0f },
        };
        fill_polygon(center, points, 5, scale, color);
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
        fill_polygon(center, points, 6, scale, color);
        break;
    }
    }
}
