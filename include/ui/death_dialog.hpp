#pragma once

#include <raylib.h>

#include <string>

#include "ui/modal_stack.hpp"

enum class death_dialog_action {
    none,
    respawn,
    quit_to_title
};

class death_dialog: public modal_layer {
public:
    bool visible() const override { return visible_; }
    bool captures_pointer() const override { return visible_; }
    bool blocks_settings_input() const override { return visible_; }
    bool on_escape() override { return visible_; }
    bool on_right_click() override { return visible_; }

    void open();
    void close();
    void set_respawn_station(const char* name);
    death_dialog_action update();
    void draw(int width, int height) const;

private:
    Rectangle button_rect(int width, int height, int index) const;

    bool visible_ = false;
    int pressed_ = -1;
    std::string respawn_station_;
};
