#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

enum class anchor_action {
    none,
    align_to,
    warp_to
};

class anchor_menu: public modal_layer {
public:
    void open(Vector2 mouse, int width, int height);
    void close();
    bool visible() const override;
    anchor_action update();
    void draw() const;

    bool on_escape() override;
    bool on_right_click() override;

private:
    Rectangle bounds_ {};
    bool visible_ = false;
    int pressed_ = -1;
};
