#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

class player_fleet;

enum class hangar_window_action {
    none,
    select_ship
};

struct hangar_window_result {
    hangar_window_action action = hangar_window_action::none;
    int ship_index = -1;
};

// Station-only browse window. The first page lists every ship in the player's
// hangar; picking one switches to its fitting page. Fitting edits come later.
class hangar_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return visible_; }
    bool on_escape() override;

    hangar_window_result update(const player_fleet& fleet,
                                const Rectangle& avoid);
    void draw(const player_fleet& fleet,
              const Rectangle& avoid) const;

private:
    struct layout {
        Rectangle panel {};
        Rectangle button {};
        int header_height = 0;
        int rows_top = 0;
        int row_height = 0;
        int rows_visible = 0;
    };

    layout compute_layout(const Rectangle& avoid) const;
    int row_at(const layout& l, Vector2 mouse, int row_count) const;

    bool visible_ = false;
    bool fitting_ = false;
    int selected_ = 0;
    int pressed_row_ = -1;
    bool pressed_button_ = false;
    Rectangle rect_ {};
};
