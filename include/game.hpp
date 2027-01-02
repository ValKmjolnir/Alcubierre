#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

class button;

#include "window.hpp"
#include "scenes/scene.hpp"
#include "camera.hpp"
#include "combat/warp_driver.hpp"
#include "rendering/skybox.hpp"
#include "rendering/warp_tunnel.hpp"
#include "rendering/grid.hpp"
#include "ui/anchor_menu.hpp"
#include "ui/combat_broadcast.hpp"
#include "ui/dock_status.hpp"
#include "ui/cargo_window.hpp"
#include "ui/hangar_window.hpp"
#include "ui/market_window.hpp"
#include "ui/mission_window.hpp"
#include "ui/scanner_window.hpp"
#include "ui/player_info_window.hpp"
#include "ui/clone_window.hpp"
#include "ui/repair_window.hpp"
#include "ui/drone_window.hpp"
#include "ui/ship_menu.hpp"
#include "ui/station_menu.hpp"
#include "ui/station_panel.hpp"
#include "ui/menu.hpp"
#include "ui/debug_window.hpp"
#include "ui/dev_panel.hpp"
#include "ui/death_dialog.hpp"
#include "ui/side_bar.hpp"
#include "ui/location_tag.hpp"
#include "ui/modal_stack.hpp"
#include "ui/mouse_cursor.hpp"
#include "ui/ship_brackets.hpp"
#include "ui/ship_status.hpp"
#include "ui/star_map.hpp"
#include "ui/start_screen.hpp"
#include "ui/save_slot_screen.hpp"
#include "ui/target_marker.hpp"
#include "ui/target_status.hpp"
#include "ui/target_locks.hpp"
#include "ui/target_list.hpp"
#include "ui/weapon_rack.hpp"
#include "ui/warp_status.hpp"
#include "ui/warp_anchor.hpp"
#include "utils/input_manager.hpp"
#include "economy/economy.hpp"
#include "economy/market.hpp"
#include "economy/contracts.hpp"
#include "reputation/reputation.hpp"
#include "clone/clone.hpp"
#include "exploration/anomaly.hpp"
#include "exploration/probe.hpp"
#include "exploration/scan.hpp"
#include "save/save.hpp"
#include "missions/mission.hpp"
#include "skills/skill.hpp"
#include "ship/player_fleet.hpp"
#include "ship/station_storage.hpp"
#include "scenes/site_state.hpp"

class game_scene;
class ship;
class wreck;
class relic_container;
class drone;
class targetable;
struct asteroid_rock;
class warp_anchor;

class game {
private:
    struct deployed_drone {
        drone* entity = nullptr;
        player_drone_state source {};
    };

    struct mouse_routing {
        bool camera_orbit = true;
        bool world_pick = true;
        bool hud_buttons = true;
        bool anchor_menu = true;
        bool menu_input = true;
    };

    enum class settings_context {
        title,
        in_game
    };

    enum class docked_berth {
        none,
        interior,
        exterior
    };

    game_window window_;
    std::unique_ptr<game_scene> active_scene_;
    std::unique_ptr<game_scene> pending_scene_;
    Vector3 pending_corridor_offset_ {};
    camera_3d camera_;
    skybox sky_;
    warp_tunnel tunnel_;
    grid grid_;
    menu menu_;
    debug_window debug_window_;
    dev_panel dev_panel_;
    start_screen start_screen_;
    save_slot_screen save_slots_;
    ship_status status_;
    side_bar side_bar_;
    location_tag location_tag_;
    combat_broadcast broadcast_;
    target_marker marker_;
    target_status target_status_;
    target_locks target_locks_;
    target_list target_list_;
    weapon_rack weapon_rack_;
    warp_status warp_status_;
    ship_brackets brackets_;
    anchor_menu anchor_menu_;
    ship_menu ship_menu_;
    station_menu station_menu_;
    station_panel station_panel_;
    hangar_window hangar_;
    market_window market_;
    mission_window mission_ui_;
    scanner_window scanner_;
    player_info_window player_info_ui_;
    clone_window clone_ui_;
    repair_window repair_ui_;
    drone_window drones_ui_;
    cargo_window ship_hold_;
    dock_status dock_status_;
    death_dialog death_dialog_;
    star_map map_;
    mouse_cursor cursor_;
    input_manager input_;
    modal_stack modals_;
    ambient_light ambient_;

    enum class dock_phase {
        none,
        requesting,
        accepted,
        fade_out,
        fade_in,
        undock_exit
    };

    bool started_ = false;
    bool photo_mode_ = false;
    dock_phase dock_phase_ = dock_phase::none;
    docked_berth docked_ = docked_berth::none;
    bool undocking_ = false;
    float undock_exit_elapsed_ = 0.0f;
    Vector3 undock_exit_origin_ {};
    Vector3 undock_exit_forward_ {};
    float undock_exit_yaw_rad_ = 0.0f;
    scene_id dock_origin_scene_ = scene_id::station;
    std::string dock_origin_region_ = "VERGE";
    std::string dock_origin_system_ = "KEPLER";
    float dock_timer_ = 0.0f;
    float dock_denied_timer_ = 0.0f;
    float loot_notice_timer_ = 0.0f;
    float transition_amount_ = 0.0f;

    player_fleet fleet_;
    station_storage station_storage_;
    manufacturing_state manufacturing_;
    market_state market_book_;
    contract_state contracts_;
    reputation_state reputation_;
    clone_state clone_;
    mission_state missions_;
    scan_state scan_;
    anomaly_state anomalies_;
    probe_state probes_;
    skill_state skills_;
    skill_bonuses skill_bonuses_;
    int aurels_ = 1000;
    site_state_store site_states_;
    ship* player_ship_ = nullptr;
    int player_ship_fleet_index_ = -1;
    std::vector<ship*> hostiles_;
    targetable* target_ = nullptr;
    targetable* menu_target_ = nullptr;
    const warp_anchor* active_anchor_ = nullptr;
    std::vector<std::unique_ptr<warp_anchor>> signal_anchors_;
    std::vector<int> signal_anchor_indices_;
    std::vector<int> anomaly_anchor_indices_;
    bool signal_anchor_scene_valid_ = false;
    scene_id signal_anchor_scene_ = scene_id::fleet;
    enum class save_feedback {
        none,
        saving,
        saved,
        failed
    };

    std::thread save_thread_;
    std::atomic<bool> save_worker_done_ { true };
    std::atomic<bool> save_worker_ok_ { true };
    bool save_worker_manual_ = false;
    save_feedback save_feedback_state_ = save_feedback::none;
    float save_feedback_seconds_ = 0.0f;
    button* save_button_ = nullptr;
    int active_save_slot_ = 0;
    std::string active_slot_name_;
    int continue_save_slot_ = -1;
    bool continue_save_valid_ = false;
    bool in_pod_ = false;
    bool player_dead_ = false;
    float death_elapsed_ = 0.0f;
    wreck* pending_wreck_ = nullptr;
    ship_action pending_wreck_action_ = ship_action::none;
    wreck* salvage_wreck_ = nullptr;
    float salvage_remaining_ = 0.0f;
    relic_container* pending_container_ = nullptr;
    relic_container* hack_container_ = nullptr;
    float hack_remaining_ = 0.0f;
    struct notice_line {
        std::string text;
        float remaining = 0.0f;
    };
    std::vector<notice_line> notices_;
    std::vector<deployed_drone> deployed_drones_;
    std::vector<drone*> drone_view_;
    asteroid_rock* pending_mine_target_ = nullptr;
    float drone_orbit_phase_ = 0.0f;
    double simulation_accumulator_ = 0.0;
    warp_driver warp_;
    Vector3 star_turn_from_ {};
    Vector3 star_turn_to_ {};
    bool star_turn_active_ = false;
    Vector3 hole_turn_from_ {};
    Vector3 hole_turn_to_ {};
    bool hole_turn_active_ = false;

    Vector2 press_position_ {};
    bool pick_armed_ = false;
    bool target_lock_pressed_ = false;
    double last_pick_time_ = -1.0;
    Vector2 last_pick_position_ {};
    int settings_layout_width_ = 0;
    int settings_layout_height_ = 0;
    settings_context settings_context_ = settings_context::title;
    bool return_to_title_pending_ = false;

public:
    game();
    ~game();
    void run();

private:
    mouse_routing route_mouse() const;
    void setup_scene();
    void enter_initial_scene();
    void init_fresh_progress();
    bool can_save() const;
    bool build_save_file(save_file& file) const;
    void request_save();
    void request_manual_save();
    void launch_save_worker(bool manual);
    void finish_save_worker();
    void poll_save_worker();
    void join_save_worker();
    void set_save_button_text(const char* text);
    void draw_save_feedback() const;
    bool load_saved_game(int slot);
    void reset_to_new_game();
    void open_save_slots();
    void refresh_save_slots();
    void refresh_continue_slot();
    void handle_slot_screen_action(const slot_screen_result& result);
    void enter_scene(std::unique_ptr<game_scene> next);
    void adopt_scene(std::unique_ptr<game_scene> next);
    void apply_anomaly_layout(game_scene& scene) const;
    void prepare_pending_scene(scene_id destination, const Vector3& destination_end);
    void setup_ui();
    void build_settings_menu();
    void open_settings(settings_context context);
    void return_to_title();
    void setup_post_processing();
    void start_docking_request();
    void advance_docking(float dt);
    bool fitting_allowed() const;
    bool fit_weapon(int slot_index, const char* weapon_id);
    bool clear_slot(int slot_index);
    void enter_docked_scene();
    void switch_active_ship(int index);
    void start_undocking();
    void begin_exterior_undock();
    void advance_exterior_undock();
    void clamp_undock_camera();
    bool docking_active() const { return dock_phase_ != dock_phase::none; }
    bool station_docked() const { return docked_ != docked_berth::none; }

    void sync_player_runtime();
    dev_panel_context build_dev_context() const;
    void handle_dev_action(const dev_panel_result& action);
    void handle_input();
    void toggle_star_map();
    void refresh_signal_anchors();
    void apply_skill_bonuses();
    void push_notice(const std::string& text);
    void notify_reputation_changes(const reputation_state& before);
    void refresh_reputation_relations();
    void draw_notices() const;
    void toggle_photo_mode();
    void update(float dt);
    void simulate(float dt);
    void present(float dt);
    void render();
    void update_target_lock();
    void handle_warp_jump();
    void handle_player_ship_destroyed();
    void respawn_at_clone_station();
    void grant_starter_corvette(scene_id station);
    void perform_wreck_action(wreck& target, ship_action action);
    void update_wreck_actions(float dt);
    void perform_container_action(relic_container& target);
    void update_container_actions(float dt);
    float drone_control_range() const;
    bool can_target_asteroid() const;
    bool is_floating_window(const modal_layer* layer) const;
    player_ship_state* current_ship_state();
    drone_window_context make_drone_context();
    player_info_context player_info_ctx() const;
    repair_window_context make_repair_context() const;

    bool repair_at_station();
    void launch_drones();
    void recall_all_drones();
    void mine_drones();
    void issue_mine_orders(asteroid_rock& rock);
    void update_pending_mine();
    void engage_drones();
    void update_deployed_drones();
    void recover_deployed_drones();
    void lose_deployed_drones();
    void warp_to_signal(int index);
    void warp_to_site(scene_id destination);
    void launch_probe();
    void recall_probes();
    void append_anchor_map_markers(std::vector<map_marker>& markers) const;
    void append_anomaly_map_markers(std::vector<map_marker>& markers) const;
    void append_signal_map_markers(std::vector<map_marker>& markers) const;
    relic_container* raycast_container(
        const Ray& ray, const std::vector<relic_container*>& candidates) const;
    ship* raycast_ship(const Ray& ray, const std::vector<ship*>& candidates) const;
    asteroid_rock* raycast_asteroid(
        const Ray& ray, const std::vector<asteroid_rock*>& candidates) const;
    wreck* raycast_wreck(const Ray& ray, const std::vector<wreck*>& candidates) const;
    ship* selected_ship() const;
    bool target_uses_status_card() const;
    Rectangle target_card_bounds() const;
    void issue_double_click_order();
    void close_ship_menu();
    void select_target_at_mouse();
    void set_target(targetable* target);
    void clear_target();
};
