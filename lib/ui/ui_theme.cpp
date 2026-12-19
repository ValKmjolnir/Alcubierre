#include "ui/ui_theme.hpp"

void draw_title_box(const Rectangle& rect, bool enabled, bool hovered) {
    Color background = ui_title_style::fill;
    if (hovered) {
        background = ui_title_style::fill_hover;
    }
    DrawRectangleRec(rect, background);

    Color border = ui_title_style::border;
    if (!enabled) {
        border = ui_title_style::border_disabled;
    } else if (hovered) {
        border = ui_title_style::border_active;
    }
    DrawRectangleLinesEx(rect, 1.0f, border);
}
