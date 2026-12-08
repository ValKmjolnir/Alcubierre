#pragma once

#include <raylib.h>

// Small targeting reticle used wherever a lock has to be shown without text:
// an open crosshair with an acquisition ring while the lock is still
// completing, and a closed crosshair once it is held.
namespace lock_badge {

void draw(Vector2 center, float radius, float progress, bool locked,
          Color color);

}
