#pragma once

#include <raylib.h>

enum class ship_action {
    none,
    approach,
    orbit,
    keep_at_range,
    align_to
};

class ship_menu {
public:
    void open(Vector2 mouse, int width, int height);
    void close();
    bool visible() const;
    ship_action update();
    void draw() const;

private:
    Rectangle bounds_ {};
    bool visible_ = false;
    int pressed_ = -1;
};
