#pragma once

#include <raylib.h>

// Fixed-size asteroid silhouette used by the targets list. Same screen-space
// convention and scale as draw_ship_glyph.
void draw_asteroid_glyph(Vector2 center, float scale, Color color);
