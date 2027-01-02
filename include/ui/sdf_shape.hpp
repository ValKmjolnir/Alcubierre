#pragma once

#include <raylib.h>

// Antialiased circles, rings and arcs drawn through one SDF shader.
// Angles follow raylib's DrawRing convention: degrees, 0 = +x, clockwise.
namespace sdf_shape {

void draw_disc(Vector2 center, float radius, Color color);

void draw_ring(Vector2 center, float inner_radius, float outer_radius,
               float start_angle, float end_angle, Color color);

}
