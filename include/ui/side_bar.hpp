#pragma once

#include <raylib.h>

enum class side_bar_action {
    none,
    player_info,
    map,
    scan,
    grid,
    targets,
    drones,
    hold,
    photo,
    menu
};

// Persistent vertical command rail along the left screen edge.
class side_bar {
public:
    static int width();
    static bool contains(int x, int y);
    static side_bar_action action_for(int index);

    side_bar_action update(bool enabled);
    void cancel_input() { pressed_ = -1; }
    void draw(bool grid_on, bool grid_available, bool targets_on,
              bool targets_available, bool hold_open, bool hold_available,
              bool menu_open, bool scan_open, bool scan_available,
              bool drone_open, bool drone_available,
              bool player_info_open) const;

private:
    static Rectangle button_rect(int index);
    static int hovered_button();

    int pressed_ = -1;
};
