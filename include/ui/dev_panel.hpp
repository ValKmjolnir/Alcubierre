#pragma once

#include <raylib.h>

#include "clone/clone.hpp"
#include "reputation/reputation.hpp"
#include "scenes/scene_id.hpp"
#include "ui/modal_stack.hpp"

class station_storage;
class player_fleet;
class game_scene;
class targetable;
class ship;
struct skill_state;
struct market_state;
struct contract_state;

enum class dev_panel_action {
    none,
    goto_scene,
    reset_scene,
    dock_at,
    spawn_friendly_ship,
    spawn_hostile_ship,
    skip_economy,
    step_simulation,
    set_standing,
    set_aurels,
    add_station_item,
    remove_station_item,
    add_ship_item,
    add_drone,
    set_skill_level,
    clone_install,
    clone_remove,
    clone_update_home,
    damage_player_ship,
    kill_player_ship,
    repair_player_ship,
    respawn_at_clone_station,
    select_target,
    clear_target,
    kill_target,
    manual_save
};

struct dev_panel_context {
    const reputation_state* reputation = nullptr;
    const clone_state* clone = nullptr;
    const station_storage* storage = nullptr;
    const player_fleet* fleet = nullptr;
    const market_state* market = nullptr;
    const contract_state* contracts = nullptr;
    const skill_state* skills = nullptr;
    const game_scene* scene = nullptr;
    const targetable* target = nullptr;
    const ship* player_ship = nullptr;
    int aurels = 0;
    scene_id dock_origin = scene_id::station;
    bool docked = false;
    bool in_pod = false;
    bool player_dead = false;
};

struct dev_panel_result {
    dev_panel_action action = dev_panel_action::none;
    faction_id faction = faction_id::none;
    scene_id scene = scene_id::station;
    scene_id station = scene_id::station;
    const char* item_id = nullptr;
    const char* implant_id = nullptr;
    implant_slot slot = implant_slot::weapon;
    int amount = 0;
    int index = -1;
    int level = 0;
    double seconds = 0.0;
};

// Debug/test panel. It only reads model state and returns an action; the game
// applies every action through its existing main-logic functions.
class dev_panel: public modal_layer {
public:
    void open();
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return captures_pointer(); }
    bool on_escape() override;

    dev_panel_result update(const dev_panel_context& ctx);
    void draw(const dev_panel_context& ctx) const;

private:
    enum class tab {
        world,
        reputation,
        resources,
        clone,
        target
    };

    struct layout {
        float scale = 1.0f;
        Rectangle panel {};
        Rectangle close {};
        Rectangle tabs[5] {};
        int padding = 0;
        int header_height = 0;
        int tabs_top = 0;
        int tabs_height = 0;
        int content_top = 0;
        int content_bottom = 0;
        int content_left = 0;
        int content_right = 0;
    };

    Rectangle default_rect() const;
    layout layout_for(const Rectangle& panel) const;
    int tab_at(const layout& l, Vector2 mouse) const;

    dev_panel_result update_world(const layout& l,
                                  const dev_panel_context& ctx);
    dev_panel_result update_reputation(const layout& l,
                                       const dev_panel_context& ctx);
    dev_panel_result update_resources(const layout& l,
                                      const dev_panel_context& ctx);
    dev_panel_result update_clone(const layout& l,
                                  const dev_panel_context& ctx);
    dev_panel_result update_target(const layout& l,
                                   const dev_panel_context& ctx);

    void draw_world(const layout& l, const dev_panel_context& ctx) const;
    void draw_reputation(const layout& l,
                         const dev_panel_context& ctx) const;
    void draw_resources(const layout& l,
                        const dev_panel_context& ctx) const;
    void draw_clone(const layout& l, const dev_panel_context& ctx) const;
    void draw_target(const layout& l, const dev_panel_context& ctx) const;

    bool visible_ = false;
    tab tab_ = tab::world;
    bool scene_selected_initialized_ = false;

    int scene_selected_ = 0;
    int scene_scroll_ = 0;
    int item_selected_ = 0;
    int item_scroll_ = 0;
    int station_choice_ = 0;
    int implant_selected_ = 0;
    int implant_scroll_ = 0;
    int skill_selected_ = 0;
    int target_selected_ = 0;
    int target_scroll_ = 0;

    bool dragging_ = false;
    Vector2 drag_offset_ {};
    Rectangle rect_ {};
};
