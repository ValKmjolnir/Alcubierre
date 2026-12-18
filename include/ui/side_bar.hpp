#pragma once

#include <raylib.h>

enum class side_bar_action {
    none,
    map,
    grid,
    targets,
    photo,
    menu
};

// Persistent vertical command rail along the left screen edge.
class side_bar {
public:
    static int width();
    static bool contains(int x, int y);

    side_bar_action update(bool enabled);
    void cancel_input() { pressed_ = -1; }
    void draw(bool grid_on, bool grid_available, bool targets_on,
              bool targets_available, bool menu_open) const;

private:
    static Rectangle button_rect(int index);
    static int hovered_button();

    int pressed_ = -1;
};
