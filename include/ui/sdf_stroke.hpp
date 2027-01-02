#pragma once

#include <raylib.h>

#include <vector>

// Antialiased thick polylines drawn through one SDF stroke shader.
namespace sdf_stroke {

struct stroke {
    std::vector<Vector2> points;
    Color color { 255, 255, 255, 255 };
};

void draw(const std::vector<stroke>& strokes, float thickness);

}
