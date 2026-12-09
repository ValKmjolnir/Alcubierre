#pragma once

#include <raylib.h>

#include "ship/ship_class.hpp"

// Fixed-size ship-class silhouette used by the in-space brackets and the
// targets list. Callers scale it through `scale` so both stay the same shape.
void draw_ship_glyph(Vector2 center, ship_size size, float scale, Color color);
