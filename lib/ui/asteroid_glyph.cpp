#include "ui/asteroid_glyph.hpp"

void draw_asteroid_glyph(Vector2 center, float scale, Color color) {
    const Vector2 points[] = {
        { 0.4f, -4.8f },
        { -3.6f, -2.8f },
        { -4.6f, 0.8f },
        { -2.8f, 3.6f },
        { 0.6f, 4.6f },
        { 3.4f, 3.4f },
        { 4.8f, 0.0f },
        { 3.6f, -3.2f },
    };
    constexpr int kCount = static_cast<int>(sizeof(points) / sizeof(points[0]));
    for (int i = 0; i < kCount; i++) {
        const Vector2& a = points[i];
        const Vector2& b = points[(i + 1) % kCount];
        DrawTriangle(
            center,
            { center.x + a.x * scale, center.y + a.y * scale },
            { center.x + b.x * scale, center.y + b.y * scale },
            color);
    }
}
