#pragma once

#include <raylib.h>

// Shared top-right close button used by every floating UI window.
Rectangle close_button_rect(const Rectangle& panel);
bool close_button_hit(const Rectangle& panel, const Vector2& mouse);
void draw_close_button(const Rectangle& rect, bool hot);
