#pragma once

#include <raylib.h>

struct weapon_def;

// Draws a compact vector glyph for a fitted weapon: turrets for projectile
// guns, lances for beams, a crosshair for defensive batteries, a plus for
// support modules and a crystal for mining lasers.
void draw_weapon_glyph(Vector2 center, float scale, const weapon_def& def,
                       Color color);
