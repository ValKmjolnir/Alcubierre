#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"
#include "scenes/scene_id.hpp"

class player_fleet;
class station_storage;
struct skill_state;

enum class hangar_window_action {
    none,
    select_ship,
    fit_weapon,
    clear_slot,
    load_drone,
    unload_drone
};

struct hangar_window_result {
    hangar_window_action action = hangar_window_action::none;
    int ship_index = -1;
    int slot_index = -1;
    const char* weapon_id = nullptr;
    const char* drone_id = nullptr;
};

// Station-only fitting browser. The first page lists every ship in the
// player's hangar; picking one opens its fitting page where a hardpoint and
// a compatible module can be selected.
class hangar_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    hangar_window_result update(const player_fleet& fleet,
                                const station_storage& storage,
                                const skill_state& skills,
                                scene_id station,
                                const Rectangle& avoid);
    void draw(const player_fleet& fleet,
              const station_storage& storage,
              const skill_state& skills,
              scene_id station,
              const Rectangle& avoid) const;

private:
    enum class press_kind {
        none,
        close,
        button,
        button2,
        ship_row,
        slot_row,
        weapon_row,
        drone_bay_row,
        drone_station_row
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle button {};
        Rectangle button2 {};
        Rectangle slots_area {};
        Rectangle weapons_area {};
        int header_height = 0;
        int column_header_height = 0;
        int rows_top = 0;
        int row_height = 0;
        int rows_visible = 0;
    };

    layout compute_layout(const Rectangle& avoid) const;
    layout layout_for(const Rectangle& panel) const;
    int row_at(const Rectangle& area, const layout& l,
               Vector2 mouse, int row_count) const;

    bool visible_ = false;
    bool fitting_ = false;
    bool drone_page_ = false;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    int selected_ = 0;
    int selected_slot_ = 0;
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
};
