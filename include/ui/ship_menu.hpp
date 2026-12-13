#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

enum class ship_action {
    none,
    approach,
    orbit,
    keep_at_range,
    align_to
};

class ship_menu: public modal_layer {
public:
    void open(Vector2 mouse, int width, int height);
    void close();
    bool visible() const override;
    ship_action update();
    void draw() const;

    bool on_escape() override;
    bool on_right_click() override;

private:
    Rectangle bounds_ {};
    bool visible_ = false;
    int pressed_ = -1;
};
