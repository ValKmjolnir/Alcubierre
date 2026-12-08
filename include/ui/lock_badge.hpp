#pragma once

#include <raylib.h>

// Small padlock glyph used wherever a targeting lock has to be shown without
// text: an outlined, partially open lock with an acquisition ring while the
// lock is still completing, and a filled lock once it is held.
namespace lock_badge {

void draw(Vector2 center, float radius, float progress, bool locked,
          Color color);

}
