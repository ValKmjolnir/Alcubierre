#pragma once

#include <raylib.h>

#include <string>

#include "ui/modal_stack.hpp"

enum class station_panel_action {
    none,
    storage,
    hangar,
    market,
    mission,
    skill,
    clone,
    undock
};

// Fixed station information panel shown on the right side while docked.
class station_panel: public modal_layer {
public:
    void set_visible(bool flag);
    void set_ship_name(const char* name);

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;

    Rectangle bounds() const { return panel_bounds(); }
    static station_panel_action action_for(int index);
    station_panel_action update();
    void draw(const char* region, const char* system, int aurels,
              const char* faction, int standing_tenths) const;

private:
    Rectangle panel_bounds() const;
    Rectangle button_bounds(const Rectangle& panel, int index) const;

    bool visible_ = false;
    int pressed_ = -1;
    std::string ship_name_;
};
