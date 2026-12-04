#pragma once

#include <raylib.h>

#include "ui/widget/widget.hpp"
#include "utils/game_config.hpp"

struct int_option {
    int value;
    const char* label;
};

// Like selector, but steps through a list of int values stored in game_config
// instead of screen resolutions.
class int_selector: public widget {
private:
    int x;
    int y;
    int width;
    int height;

    Color color;

    const int_option* options = nullptr;
    int option_count = 0;
    int pressed_side = 0;

    config_get_int_funcptr get_value = nullptr;
    config_set_int_funcptr set_value = nullptr;

private:
    Rectangle arrow_left() const;
    Rectangle arrow_right() const;
    Rectangle middle() const;
    int current_index() const;
    void draw_text_centered(const Rectangle& target,
                            const char* text,
                            int fontsize,
                            Color color);

public:
    int_selector(int x,
                 int y,
                 int width,
                 int height,
                 Color color,
                 const int_option* options,
                 int option_count,
                 config_get_int_funcptr gf,
                 config_set_int_funcptr cf) :
        x(x), y(y),
        width(width), height(height),
        color(color), options(options), option_count(option_count),
        get_value(gf), set_value(cf) {}

    void draw() override;
    void move(int dx, int dy) override;
    bool is_hovered(int mouse_x, int mouse_y) const override;
    void mouse_press_call_back() override;
    void mouse_release_call_back() override;
};
