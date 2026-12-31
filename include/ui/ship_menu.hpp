#pragma once

#include <raylib.h>

#include "combat/targetable.hpp"
#include "ui/modal_stack.hpp"

enum class ship_action {
    none,
    approach,
    orbit,
    keep_at_range,
    align_to,
    loot,
    salvage,
    hack
};

class ship_menu: public modal_layer {
public:
    void open(Vector2 mouse, int width, int height,
              target_kind kind = target_kind::ship,
              bool wreck_has_cargo = true);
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
    target_kind kind_ = target_kind::ship;
    bool wreck_has_cargo_ = true;
};
