#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

#include "game.hpp"
#include "ui/ui_metrics.hpp"
#include "utils/game_config.hpp"
#include "utils/units.hpp"
#include "scenes/grid_scene.hpp"
#include "scenes/station_interior_scene.hpp"
#include "scenes/system_layout.hpp"
#include "combat/combat_feed.hpp"
#include "combat/loot.hpp"
#include "combat/targetable.hpp"
#include "combat/warp_timing.hpp"
#include "combat/weapon_def.hpp"
#include "economy/economy.hpp"
#include "object/asteroid_field.hpp"
#include "object/black_hole.hpp"
#include "object/drone.hpp"
#include "object/relic_container.hpp"
#include "object/wreck.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_repair.hpp"

namespace {

constexpr bool kShowExitCorridor = true;
constexpr float kWreckInteractRange = 250.0f;
constexpr float kSalvageSeconds = 3.0f;
constexpr float kLootNoticeSeconds = 1.5f;
constexpr float kHackSeconds = 4.0f;
constexpr float kPodDeathSeconds = 2.4f;
constexpr float kSignalWarpDistanceAu = 6.0f;
constexpr int kStarterProbes = 20;

Vector3 signal_anchor_position(int signal_index) {
    const float bearing = (float(signal_index) * 115.0f + 40.0f) * DEG2RAD;
    const Vector3 direction { sinf(bearing), 0.0f, cosf(bearing) };
    return Vector3Scale(direction, kSignalWarpDistanceAu * kWarpUnitsPerAu);
}

const char* signal_map_label(int index) {
    static const std::vector<std::string> labels = [] {
        std::vector<std::string> out;
        const signal_def* defs = signal_definitions();
        for (int i = 0; i < signal_definition_count(); i++) {
            out.push_back(std::string(defs[i].name) + " / "
                          + signal_kind_label(defs[i].kind));
        }
        return out;
    }();
    if (index < 0 || index >= int(labels.size())) {
        return "";
    }
    return labels[static_cast<size_t>(index)].c_str();
}

const char* anomaly_map_label(int index) {
    static const std::vector<std::string> labels = [] {
        std::vector<std::string> out;
        const anomaly_def* defs = anomaly_definitions();
        for (int i = 0; i < anomaly_definition_count(); i++) {
            out.push_back(std::string(defs[i].name) + " / "
                          + signal_kind_label(defs[i].kind));
        }
        return out;
    }();
    if (index < 0 || index >= int(labels.size())) {
        return "";
    }
    return labels[static_cast<size_t>(index)].c_str();
}

scene_id nearest_station_for(scene_id current) {
    switch (current) {
    case scene_id::cygnus_gate:
    case scene_id::cygnus_relay:
    case scene_id::cygnus_shoal:
    case scene_id::cygnus_periapsis:
    case scene_id::cygnus_picket:
    case scene_id::cygnus_data:
    case scene_id::cygnus_combat:
    case scene_id::cygnus_cache:
        return scene_id::cygnus_relay;
    default:
        return scene_id::station;
    }
}

void add_cargo_entries(std::vector<cargo_entry>& dst,
                       const std::vector<cargo_entry>& src) {
    for (const cargo_entry& entry : src) {
        cargo_add(dst, entry.item_id.c_str(), entry.count);
    }
}
// A hitch must never let navigation, lock timers or weapon cycles integrate a
// whole second in one step.
constexpr float kMaxFrameTime = 1.0f / 30.0f;
// Gameplay runs on a fixed step so those timers do not drift with the render
// frame rate; rendering and UI stay on the frame clock.
constexpr float kSimulationStep = 1.0f / 60.0f;
constexpr int kMaxSimulationSteps = 2;

constexpr float kDockRequestSeconds = 0.7f;
constexpr float kDockAcceptedSeconds = 1.0f;
constexpr float kDockDeniedSeconds = 1.6f;
constexpr float kDockFadeOutSeconds = 0.7f;
constexpr float kDockFadeInSeconds = 0.7f;

// Exterior undock: slip out of the station's docking harbour bore and settle
// clear of it, with a symmetric accelerate / cruise / decelerate envelope.
constexpr float kUndockExitDistance = 230.0f;
constexpr float kUndockExitSeconds = 3.8f;
constexpr float kUndockExitRampSeconds = 1.4f;
constexpr float kUndockExitCameraMinDistance = 8.0f;
constexpr float kUndockExitCameraMaxDistance = 60.0f;
constexpr float kUndockExitCameraMinPitch = -0.5f;
constexpr float kUndockExitCameraMaxPitch = 0.9f;
constexpr float kDefaultCameraMinDistance = 8.0f;
constexpr float kDefaultCameraMaxDistance = 6000.0f;
constexpr float kDefaultCameraMinPitch = -1.5f;
constexpr float kDefaultCameraMaxPitch = 1.5f;

float camera_min_distance_for(const ship* player) {
    return fmaxf(kDefaultCameraMinDistance,
                 player ? player->camera_min_distance() : 0.0f);
}

bool ship_uses_exterior_berth(const ship_class_def* cls) {
    return cls && ship_size_is_capital(cls->size);
}

// Safe exterior around the station's forward docking harbour: inside the
// recessed bore behind the mouth, or in open space once clear of the rails.
bool dock_exit_free(const Vector3& p, const Vector3& origin,
                    const Vector3& forward) {
    const Vector3 rel = Vector3Subtract(p, origin);
    const float along = Vector3DotProduct(rel, forward);
    const Vector3 lateral = Vector3Subtract(
        rel, Vector3Scale(forward, along));
    const float radius = Vector3Length(lateral);
    const bool open_front = along >= 62.0f && radius <= 80.0f;
    const bool inside_bore = along >= -35.0f && along < 62.0f
        && radius <= 26.0f;
    return open_front || inside_bore;
}

template<typename FreePoint>
void clamp_camera_to_free(camera_3d& camera, FreePoint is_free) {
    const Vector3 target = camera.target();
    const Vector3 desired = camera.position();
    if (!is_free(target) || is_free(desired)) {
        return;
    }
    const Vector3 delta = Vector3Subtract(desired, target);
    const float length = Vector3Length(delta);
    if (length < 1e-4f) {
        return;
    }
    const float step = fmaxf(length / 64.0f, 0.5f);
    float last_inside = 0.0f;
    float first_outside = length;
    for (float d = step; d < length; d += step) {
        const Vector3 p = Vector3Add(
            target, Vector3Scale(delta, d / length));
        if (!is_free(p)) {
            first_outside = d;
            break;
        }
        last_inside = d;
    }
    float lo = last_inside;
    float hi = first_outside;
    for (int i = 0; i < 10; i++) {
        const float mid = (lo + hi) * 0.5f;
        const Vector3 p = Vector3Add(
            target, Vector3Scale(delta, mid / length));
        if (is_free(p)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const float safe = fmaxf(lo - 0.75f, 2.0f);
    camera.set_position(Vector3Add(
        target, Vector3Scale(delta, safe / length)));
}

const char* ship_size_label(ship_size size) {
    switch (size) {
    case ship_size::capsule: return "CAPSULE";
    case ship_size::frigate: return "FRIGATE";
    case ship_size::destroyer: return "DESTROYER";
    case ship_size::cruiser: return "CRUISER";
    case ship_size::battlecruiser: return "BATTLECRUISER";
    case ship_size::battleship: return "BATTLESHIP";
    case ship_size::carrier: return "CARRIER";
    case ship_size::dreadnought: return "DREADNOUGHT";
    case ship_size::supercarrier: return "SUPERCARRIER";
    case ship_size::titan: return "TITAN";
    }
    return "TITAN";
}

std::string ship_hold_subtitle(const player_ship_state& state) {
    const ship_class_def* cls = find_ship_class(state.class_id.c_str());
    if (!cls) {
        return state.class_id;
    }
    return std::string(cls->name) + "  /  " + ship_size_label(cls->size);
}

std::unique_ptr<game_scene> make_scene(
    scene_id id, const player_ship_state& player_state,
    site_state_store* site_states) {
    return std::make_unique<grid_scene>(
        lighting_system::instance(), grid_def_for(id), &player_state,
        site_states);
}

std::unique_ptr<game_scene> make_station_interior_scene(
    const player_ship_state& player_state,
    const std::string& region,
    const std::string& system) {
    return std::make_unique<station_interior_scene>(
        lighting_system::instance(), player_state, region, system);
}

std::unique_ptr<game_scene> make_empty_station_interior_scene(
    const std::string& region,
    const std::string& system) {
    return std::make_unique<station_interior_scene>(
        lighting_system::instance(), player_ship_state {}, region, system,
        false);
}

float smooth_transition(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

std::string station_display_name(scene_id station) {
    const grid_def& def = grid_def_for(station);
    return std::string(def.system) + " " + def.site;
}

float undock_exit_distance(float t) {
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= kUndockExitSeconds) {
        return kUndockExitDistance;
    }
    const float peak = kUndockExitDistance
        / (kUndockExitSeconds - kUndockExitRampSeconds);
    const float accel = peak / kUndockExitRampSeconds;
    if (t <= kUndockExitRampSeconds) {
        return 0.5f * accel * t * t;
    }
    const float cruise_end = kUndockExitSeconds - kUndockExitRampSeconds;
    if (t <= cruise_end) {
        const float accel_distance =
            0.5f * peak * kUndockExitRampSeconds;
        return accel_distance
            + peak * (t - kUndockExitRampSeconds);
    }
    const float remaining = kUndockExitSeconds - t;
    return kUndockExitDistance - 0.5f * accel * remaining * remaining;
}

}

// ============================================================================
// Constructor
// ============================================================================

game::game()
    : window_(game_config::singleton().get_resolution_width(),
              game_config::singleton().get_resolution_height(),
              "Alcubierre Warp Drive")
    , camera_(
        Vector3 { 8.0f, 10.0f, 38.0f },
        Vector3 { 0.0f, 0.0f, 0.0f },
        Vector3 { 0.0f, 1.0f, 0.0f },
        45.0f)
    , sky_()
    , grid_(10.0f, 320.0f, Color { 120, 200, 255, 255 })
    , menu_(window_)
    , debug_window_(window_)
    , start_screen_(window_)
    , save_slots_(window_)
    , status_(window_)
    , target_status_(window_)
    , target_locks_(window_)
    , cursor_()
    , input_()
{
    SetTargetFPS(game_config::singleton().get_max_fps());
    SetRandomSeed(static_cast<unsigned int>(time(nullptr)));

    Image icon = LoadImage("assets/logo/icon.png");
    SetWindowIcon(icon);
    UnloadImage(icon);

    tunnel_.load();
    init_fresh_progress();

    setup_scene();
    setup_ui();
    setup_post_processing();
    refresh_continue_slot();
}

game::~game() {
    if (can_save()) {
        request_save();
    }
    join_save_worker();
    tunnel_.unload();
    lighting_system::instance().remove(&ambient_);
}

// ============================================================================
// Scene setup
// ============================================================================

void game::setup_scene() {
    window_.set_clip_planes(0.25f, 80000.0f);

    ambient_.set_sky_color({ 0.40f, 0.44f, 0.52f });
    ambient_.set_ground_color({ 0.10f, 0.11f, 0.13f });
    ambient_.set_intensity(1.0f);
    lighting_system::instance().add(&ambient_);

    enter_initial_scene();
}

void game::enter_initial_scene() {
    const grid_def& station = grid_def_for(scene_id::station);
    dock_origin_scene_ = scene_id::station;
    dock_origin_region_ = station.region;
    dock_origin_system_ = station.system;
    enter_docked_scene();
}

void game::enter_scene(std::unique_ptr<game_scene> next) {
    next->build(window_);
    apply_anomaly_layout(*next);
    adopt_scene(std::move(next));
}

void game::apply_anomaly_layout(game_scene& scene) const {
    const int index = anomaly_for_site(scene.id());
    if (index < 0) {
        return;
    }
    if (scene.has_star()) {
        scene.set_star_direction(
            anomaly_star_direction(anomalies_, index));
    }
    if (scene.has_black_hole()) {
        scene.set_black_hole_direction(
            anomaly_black_hole_direction(anomalies_, index));
    }
    for (const warp_anchor& anchor : scene.anchors()) {
        const scene_id destination = anchor.destination();
        if (anomaly_for_site(destination) >= 0) {
            continue;
        }
        const Vector3 position = Vector3Scale(
            anomaly_site_direction(anomalies_, index, destination),
            anomaly_site_distance_au(anomalies_, index, destination)
                * kWarpUnitsPerAu);
        scene.set_anchor_position(destination, position);
    }
}

void game::adopt_scene(std::unique_ptr<game_scene> next) {
    recover_deployed_drones();
    warp_.reset();
    simulation_accumulator_ = 0.0;
    star_turn_active_ = false;
    star_turn_from_ = {};
    star_turn_to_ = {};
    hole_turn_active_ = false;
    hole_turn_from_ = {};
    hole_turn_to_ = {};

    active_scene_ = std::move(next);
    if (active_scene_->id() == scene_id::station_interior) {
        docked_ = docked_berth::interior;
    } else if (docked_ != docked_berth::exterior) {
        docked_ = docked_berth::none;
    }

    player_ship_ = active_scene_->player();
    player_ship_fleet_index_ = fleet_.active_index();
    if (player_ship_) {
        player_ship_->set_ore_callback([this](const char* ore_id, int amount) {
            if (!in_pod_ && !fleet_.empty()) {
                player_fleet_add_cargo(fleet_.active(), ore_id, amount);
            }
        });
    }
    active_scene_->apply_reputation(reputation_);
    hostiles_ = active_scene_->hostiles();
    combat_feed::singleton().clear();
    combat_feed::singleton().set_player(player_ship_);
    active_anchor_ = nullptr;
    signal_anchor_indices_.clear();
    anomaly_anchor_indices_.clear();
    signal_anchors_.clear();
    signal_anchor_scene_valid_ = false;
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    pending_mine_target_ = nullptr;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    clear_target();
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    map_.close();
    ship_hold_.close();    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    active_scene_->set_ship_destroyed_callback([this](ship& unit) {
        if (unit.relation() == ship_relation::hostile && active_scene_) {
            mission_on_hostile_destroyed(missions_, active_scene_->id());
        }
        if (unit.faction() != faction_id::none) {
            const reputation_state before = reputation_;
            if (reputation_on_player_kill(reputation_, unit.faction(),
                                          unit.recent_attacker(),
                                          player_ship_)) {
                notify_reputation_changes(before);
            }
        }
    });
    apply_skill_bonuses();

    const bool station_interior =
        active_scene_->id() == scene_id::station_interior;
    station_panel_.set_visible(station_docked());
    if (station_docked()) {
        station_panel_.set_ship_name(
            player_ship_ ? player_ship_->ship_class().name : "");
    } else {
        hangar_.close();
    }

    if (station_interior) {
        ambient_.set_sky_color({ 0.22f, 0.28f, 0.40f });
        ambient_.set_ground_color({ 0.06f, 0.08f, 0.12f });
        ambient_.set_intensity(0.25f);
    } else {
        ambient_.set_sky_color({ 0.40f, 0.44f, 0.52f });
        ambient_.set_ground_color({ 0.10f, 0.11f, 0.13f });
        ambient_.set_intensity(1.0f);
    }

    window_.get_warp_renderer().set_velocity(Vector3 { 0.0f, 0.0f, 0.0f });
    window_.get_warp_renderer().set_warp_factor(0.0f);

    if (player_ship_) {
        camera_ = camera_3d(
            Vector3 { 8.0f, 10.0f, 38.0f },
            player_ship_->position(),
            Vector3 { 0.0f, 1.0f, 0.0f },
            45.0f);
        if (station_interior) {
            const float min_distance = fmaxf(
                12.0f,
                camera_min_distance_for(player_ship_)
                    * active_scene_->player_display_scale());
            const float max_distance = fmaxf(180.0f, min_distance * 1.25f);
            camera_.set_orbit_limits(
                min_distance, max_distance, -0.06f, 0.80f);
            camera_.set_orbit(
                fmaxf(38.0f, min_distance * 1.5f), 0.25f, 0.16f);
            camera_.set_target(player_ship_->position());
        } else {
            camera_.set_orbit_limits(
                camera_min_distance_for(player_ship_),
                kDefaultCameraMaxDistance,
                kDefaultCameraMinPitch, kDefaultCameraMaxPitch);
        }
        camera_.update(0.0f, false);
    } else if (station_interior) {
        camera_ = camera_3d(
            Vector3 { 8.0f, 10.0f, 38.0f },
            Vector3 { 0.0f, -30.0f, 0.0f },
            Vector3 { 0.0f, 1.0f, 0.0f },
            45.0f);
        camera_.set_orbit_limits(12.0f, 180.0f, -0.06f, 0.80f);
        camera_.set_orbit(38.0f, 0.25f, 0.16f);
        camera_.set_target(Vector3 { 0.0f, -30.0f, 0.0f });
        camera_.update(0.0f, false);
    }
    refresh_signal_anchors();
}

void game::prepare_pending_scene(scene_id destination, const Vector3& corridor_end) {
    player_ship_state pod_state;
    pod_state.class_id = "capsule";
    const player_ship_state& carried_state =
        in_pod_ ? pod_state : fleet_.active();
    std::unique_ptr<game_scene> next = make_scene(
        destination, carried_state, &site_states_);
    next->build(window_);
    apply_anomaly_layout(*next);
    next->apply_reputation(reputation_);

    const Vector3 player_position = next->player()
        ? next->player()->position()
        : Vector3 { 0.0f, 0.0f, 0.0f };

    if (kShowExitCorridor) {
        pending_corridor_offset_ = Vector3Subtract(corridor_end, player_position);
        next->translate(pending_corridor_offset_);
    } else {
        pending_corridor_offset_ = {};
    }

    if (active_scene_
        && !TextIsEqual(active_scene_->system_name(), next->system_name())) {
        probe_lose_all(probes_);
    }

    next->set_preview_mode(
        true,
        active_scene_ && active_scene_->has_black_hole()
            && next->has_black_hole());
    next->set_preview_scale(0.0f);
    next->set_lights_active(false);
    pending_scene_ = std::move(next);
}

// ============================================================================
// UI setup
// ============================================================================

void game::build_settings_menu() {
    static const resolution_option resolutions[] = {
        { 640, 360, "640x360" },
        { 800, 400, "800x400" },
        { 1280, 720, "1280x720" },
        { 1600, 800, "1600x800" },
        { 1920, 1080, "1920x1080" },
    };

    static const int_option black_hole_levels[] = {
        { 2, "Performance" },
        { 3, "Balanced" },
        { 4, "Quality" },
    };

    static const int_option ssaa_levels[] = {
        { 125, "1.25x" },
        { 150, "1.5x" },
        { 175, "1.75x" },
        { 200, "2x" },
    };

    const ui_metrics& m = ui_metrics_current();
    const float s = m.menu_scale;
    int panel_width = int(window_.width() * 0.31f);
    if (panel_width < m.menu_min_width) {
        panel_width = m.menu_min_width;
    }
    const int row_height = ui_scaled(20, s, 16);
    const int row_font = ui_scaled(18, s, 12);
    const int row_step = ui_scaled(25, s, 16);
    const int row_y = ui_scaled(10, s, 4);
    const int checkbox_size = ui_scaled(20, s, 14);
    const int button_width = ui_scaled(240, s, 150);
    const int button_height = ui_scaled(30, s, 22);
    const int row_label_width = ui_scaled(130, s, 80);
    const int control_width = ui_scaled(200, s, 120);
    const int label_gap = ui_scaled(12, s, 6);
    const int content_left =
        (panel_width - (row_label_width + label_gap + control_width)) / 2;
    const int label_x = content_left > 0 ? content_left : 0;
    const int control_x = label_x + row_label_width + label_gap;
    const int button_x = (panel_width - button_width) / 2;
    const int back_y = row_y + row_step * 10;
    const int button_gap = ui_scaled(40, s, 26);
    const bool title_style = settings_context_ == settings_context::title;
    const int button_count = title_style ? 1 : 4;
    const int panel_height = back_y + button_gap * (button_count - 1)
        + button_height + ui_scaled(20, s, 10);
    const ui_theme theme = title_style ? ui_theme::title : ui_theme::game;
    const char* header = title_style ? "SETTINGS" : "Press ESC to toggle menu";
    const Color header_color = title_style ? ui_title_style::accent : WHITE;
    const Color label_color = title_style ? ui_title_style::text : GRAY;
    const int header_x = (panel_width - MeasureText(header, row_font)) / 2;

    menu_.reset();
    save_button_ = nullptr;
    menu_.set_theme(theme);
    menu_.set_panel_height(panel_height);
    menu_.add_new_textbox(header_x, row_y, row_label_width, row_height,
                          row_font, header_color, header);

    menu_.add_new_textbox(label_x, row_y + row_step, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "DEBUG HUD" : "Debug hud");
    menu_.add_new_checkbox(control_x, row_y + row_step, checkbox_size,
        &game_config::get_enable_debug_hud,
        &game_config::set_enable_debug_hud);

    menu_.add_new_textbox(label_x, row_y + row_step * 2, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "MAX FPS" : "Max FPS");
    menu_.add_new_slider(control_x, row_y + row_step * 2,
                         control_width, row_height, 10, 240,
        &game_config::get_max_fps,
        &game_config::set_max_fps);

    menu_.add_new_textbox(label_x, row_y + row_step * 3, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "RESOLUTION" : "Resolution");
    menu_.add_new_selector(control_x, row_y + row_step * 3,
        control_width, row_height, resolutions,
        int(sizeof(resolutions) / sizeof(resolutions[0])));

    menu_.add_new_textbox(label_x, row_y + row_step * 4, row_label_width,
                          row_height, row_font, label_color,
                          "SSAA");
    menu_.add_new_int_selector(control_x, row_y + row_step * 4,
        control_width, row_height, ssaa_levels,
        int(sizeof(ssaa_levels) / sizeof(ssaa_levels[0])),
        &game_config::get_ssaa_scale,
        &game_config::set_ssaa_scale);

    menu_.add_new_textbox(label_x, row_y + row_step * 5, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "BLOOM" : "Bloom");
    menu_.add_new_checkbox(control_x, row_y + row_step * 5, checkbox_size,
        &game_config::get_enable_bloom,
        &game_config::set_enable_bloom);

    menu_.add_new_textbox(label_x, row_y + row_step * 6, row_label_width,
                          row_height, row_font, label_color,
                          "FXAA");
    menu_.add_new_checkbox(control_x, row_y + row_step * 6, checkbox_size,
        &game_config::get_enable_fxaa,
        &game_config::set_enable_fxaa);

    menu_.add_new_textbox(label_x, row_y + row_step * 7, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "BLACK HOLE" : "Black hole");
    menu_.add_new_int_selector(control_x, row_y + row_step * 7,
        control_width, row_height, black_hole_levels,
        int(sizeof(black_hole_levels) / sizeof(black_hole_levels[0])),
        &game_config::get_black_hole_quality,
        &game_config::set_black_hole_quality);

    menu_.add_new_textbox(label_x, row_y + row_step * 8, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "INERTIA" : "Inertia");
    menu_.add_new_slider(control_x, row_y + row_step * 8,
                         control_width, row_height, 0, 20,
        &game_config::get_camera_inertia,
        &game_config::set_camera_inertia);

    menu_.add_new_textbox(label_x, row_y + row_step * 9, row_label_width,
                          row_height, row_font, label_color,
                          title_style ? "SHOW FPS" : "Show FPS");
    menu_.add_new_checkbox(control_x, row_y + row_step * 9, checkbox_size,
        &game_config::get_show_fps,
        &game_config::set_show_fps);

    menu_.add_back_button(button_x, back_y, button_width, button_height,
                          title_style ? "BACK" : "back");

    if (!title_style) {
        save_button_ = menu_.add_action_button(
            button_x, back_y + button_gap,
            button_width, button_height,
            "save game",
            [this] { request_manual_save(); });

        menu_.add_action_button(
            button_x, back_y + button_gap * 2,
            button_width, button_height,
            "back to title",
            [this] { return_to_title_pending_ = true; });

        menu_.add_new_button(
            button_x, back_y + button_gap * 3,
            button_width, button_height,
            button_operation::SET_TRUE,
            "exit game",
            &game_config::set_should_exit);
    }

    settings_layout_width_ = window_.width();
    settings_layout_height_ = window_.height();
}

void game::open_settings(settings_context context) {
    if (settings_context_ != context) {
        settings_context_ = context;
        build_settings_menu();
    }
    if (save_feedback_state_ != save_feedback::saving) {
        save_feedback_state_ = save_feedback::none;
        save_feedback_seconds_ = 0.0f;
        set_save_button_text("save game");
    }
    menu_.set_show_menu(true);
}

void game::return_to_title() {
    if (player_dead_ || death_dialog_.visible()) {
        respawn_at_clone_station();
    }
    if (can_save()) {
        poll_save_worker();
        if (save_thread_.joinable()) {
            finish_save_worker();
        }
        launch_save_worker(false);
        join_save_worker();
    }
    started_ = false;
    save_slots_.close();
    save_feedback_state_ = save_feedback::none;
    save_feedback_seconds_ = 0.0f;
    set_save_button_text("save game");
    recover_deployed_drones();
    probe_lose_all(probes_);
    menu_.set_show_menu(false);
    map_.close();
    photo_mode_ = false;
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    station_panel_.set_visible(false);
    hangar_.close();
    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    ship_hold_.close();    dev_panel_.close();
    death_dialog_.close();
    side_bar_.cancel_input();
    pick_armed_ = false;
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    in_pod_ = false;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    undocking_ = false;
    dock_phase_ = dock_phase::none;
    dock_timer_ = 0.0f;
    transition_amount_ = 0.0f;
    window_.get_transition_renderer().set_amount(0.0f);
    enter_initial_scene();
    refresh_continue_slot();
}

void game::setup_ui() {
    build_settings_menu();

    // Bottom-to-top: ESC closes the map first, then the popups, then settings.
    modals_.add(menu_);
    modals_.add(station_panel_);
    modals_.add(weapon_rack_);
    modals_.add(target_list_);
    modals_.add(hangar_);
    modals_.add(market_);
    modals_.add(mission_ui_);
    modals_.add(scanner_);
    modals_.add(player_info_ui_);
    modals_.add(clone_ui_);
    modals_.add(repair_ui_);
    modals_.add(drones_ui_);
    modals_.add(ship_hold_);
    modals_.add(dev_panel_);
    modals_.add(debug_window_);
    modals_.add(ship_menu_);
    modals_.add(station_menu_);
    modals_.add(anchor_menu_);
    modals_.add(map_);
    modals_.add(death_dialog_);
}

void game::setup_post_processing() {
    window_.get_bloom_renderer().set_bloom_threshold(0.85f);
    window_.get_bloom_renderer().set_bloom_intensity(1.2f);
    window_.get_bloom_renderer().set_bloom_blur_radius(15.0f);
    window_.get_bloom_renderer().set_bloom_streak_intensity(10.0f);

    window_.get_warp_renderer().set_velocity(Vector3 { 0.0f, 0.0f, 0.0f });
    window_.get_warp_renderer().set_bubble_radius(0.37f);
    window_.get_warp_renderer().set_wall_thickness(0.04f);
    window_.get_warp_renderer().set_exposure(2.0f);
}

// ============================================================================
// Per-frame methods
// ============================================================================

game::mouse_routing game::route_mouse() const {
    const bool pointer_blocked = !photo_mode_ && modals_.pointer_blocked();
    const bool warp_active = warp_.active();
    const bool docked = station_docked();

    const Vector2 mouse = GetMousePosition();
    const bool over_sidebar = started_ && !photo_mode_ && !map_.visible()
        && side_bar_.contains(int(mouse.x), int(mouse.y));

    mouse_routing routing;
    routing.menu_input = !modals_.settings_input_blocked() && !photo_mode_;
    routing.camera_orbit = !pointer_blocked && !over_sidebar;
    routing.world_pick = !pointer_blocked && !warp_active && !photo_mode_
        && !docking_active() && !docked && !over_sidebar;
    routing.anchor_menu = routing.world_pick;
    routing.hud_buttons = !pointer_blocked && !warp_active && !photo_mode_
        && !docking_active();
    return routing;
}

void game::refresh_signal_anchors() {
    std::vector<int> visible_signals;
    std::vector<int> visible_anomalies;
    if (started_ && active_scene_ && !station_docked()
        && active_scene_->id() != scene_id::station_interior) {
        const char* system = active_scene_->system_name();
        const signal_def* defs = signal_definitions();
        const int signal_count = signal_definition_count();
        for (int i = 0; i < signal_count; i++) {
            if (defs[i].site == active_scene_->id()) {
                continue;
            }
            if (!TextIsEqual(defs[i].system, system)) {
                continue;
            }
            if (scan_signal_state(scan_, i) == signal_state::resolved
                && scan_can_warp(scan_, i)) {
                visible_signals.push_back(i);
            }
        }
        const anomaly_def* anomaly_defs = anomaly_definitions();
        const int anomaly_count = anomaly_definition_count();
        for (int i = 0; i < anomaly_count; i++) {
            if (anomaly_defs[i].site == active_scene_->id()) {
                continue;
            }
            if (!TextIsEqual(anomaly_defs[i].system, system)) {
                continue;
            }
            if (anomaly_can_warp(anomalies_, i)) {
                visible_anomalies.push_back(i);
            }
        }
    }
    const scene_id anchor_scene = active_scene_
        ? active_scene_->id()
        : scene_id::fleet;
    if (visible_signals == signal_anchor_indices_
        && visible_anomalies == anomaly_anchor_indices_
        && signal_anchor_scene_valid_
        && signal_anchor_scene_ == anchor_scene) {
        return;
    }
    bool active_is_listed = false;
    for (const auto& anchor : signal_anchors_) {
        if (anchor.get() == active_anchor_) {
            active_is_listed = true;
        }
    }
    if (active_is_listed) {
        anchor_menu_.close();
        active_anchor_ = nullptr;
    }
    signal_anchor_indices_ = visible_signals;
    anomaly_anchor_indices_ = visible_anomalies;
    signal_anchor_scene_ = anchor_scene;
    signal_anchor_scene_valid_ = active_scene_ != nullptr;
    signal_anchors_.clear();
    const Color signal_anchor_color { 120, 255, 180, 235 };
    for (int index : signal_anchor_indices_) {
        const signal_def& def = signal_definitions()[index];
        signal_anchors_.push_back(std::make_unique<warp_anchor>(
            signal_anchor_position(index), def.name, def.site,
            signal_anchor_color));
    }
    const Color anomaly_anchor_color { 255, 196, 90, 235 };
    for (int index : anomaly_anchor_indices_) {
        const anomaly_def& def = anomaly_definitions()[index];
        signal_anchors_.push_back(std::make_unique<warp_anchor>(
            anomaly_anchor_position(anomalies_, index, active_scene_->id()),
            def.name, def.site, anomaly_anchor_color));
    }
}

void game::append_anchor_map_markers(
    std::vector<map_marker>& markers) const {
    if (!active_scene_) {
        return;
    }
    const bool interior = active_scene_->id() == scene_id::station_interior;
    const scene_id from = interior ? dock_origin_scene_ : active_scene_->id();
    const int from_anomaly = anomaly_for_site(from);
    const char* system = interior ? grid_def_for(from).system
                                  : active_scene_->system_name();
    auto add_site_marker = [&](scene_id dest) {
        if (!TextIsEqual(grid_def_for(dest).system, system)) {
            return;
        }
        bool present = false;
        for (const map_marker& marker : markers) {
            if (marker.kind == map_marker_kind::site
                && marker.destination == dest) {
                present = true;
                break;
            }
        }
        if (present) {
            return;
        }
        map_marker marker;
        if (from_anomaly >= 0) {
            marker.position = Vector3Scale(
                anomaly_site_direction(anomalies_, from_anomaly, dest),
                kWarpCorridorDistance);
            marker.distance_au = anomaly_site_distance_au(
                anomalies_, from_anomaly, dest);
        } else {
            marker.position = site_map_position(from, dest);
            marker.distance_au = site_distance_au(from, dest);
        }
        marker.label = site_label(dest);
        marker.kind = map_marker_kind::site;
        marker.destination = dest;
        markers.push_back(marker);
    };
    if (interior) {
        for (const grid_anchor_spec& anchor : grid_def_for(from).anchors) {
            add_site_marker(anchor.destination);
        }
    } else {
        for (const warp_anchor& anchor : active_scene_->anchors()) {
            add_site_marker(anchor.destination());
        }
    }
}

void game::append_anomaly_map_markers(
    std::vector<map_marker>& markers) const {
    if (!active_scene_) {
        return;
    }
    const anomaly_def* defs = anomaly_definitions();
    const int count = anomaly_definition_count();
    const bool interior = active_scene_->id() == scene_id::station_interior;
    const scene_id from = interior ? dock_origin_scene_ : active_scene_->id();
    const char* system = interior ? grid_def_for(from).system
                                  : active_scene_->system_name();
    for (int i = 0; i < count; i++) {
        if (!TextIsEqual(defs[i].system, system)
            || defs[i].site == from
            || !anomaly_can_warp(anomalies_, i)) {
            continue;
        }
        map_marker marker;
        marker.position = anomaly_map_marker_position(anomalies_, i, from);
        marker.label = anomaly_map_label(i);
        marker.kind = map_marker_kind::anomaly;
        marker.distance_au = anomaly_distance_au(anomalies_, i, from);
        marker.destination = defs[i].site;
        markers.push_back(marker);
    }
}

void game::append_signal_map_markers(
    std::vector<map_marker>& markers) const {
    if (!active_scene_) {
        return;
    }
    const signal_def* defs = signal_definitions();
    const int count = signal_definition_count();
    const bool interior = active_scene_->id() == scene_id::station_interior;
    const scene_id from = interior ? dock_origin_scene_ : active_scene_->id();
    const char* system = interior ? grid_def_for(from).system
                                  : active_scene_->system_name();
    for (int i = 0; i < count; i++) {
        if (!TextIsEqual(defs[i].system, system)
            || defs[i].site == from
            || !scan_can_warp(scan_, i)) {
            continue;
        }
        map_marker marker;
        marker.position = site_map_position(from, defs[i].site);
        marker.label = signal_map_label(i);
        marker.kind = map_marker_kind::signal;
        marker.distance_au = site_distance_au(from, defs[i].site);
        marker.signal_index = i;
        markers.push_back(marker);
    }
}

void game::apply_skill_bonuses() {
    skill_bonuses_ = skill_bonuses_for(skills_);
    apply_implant_bonuses(clone_, skill_bonuses_);
    if (player_ship_) {
        apply_piloting_bonuses(
            skill_bonuses_, skills_, player_ship_->ship_class());
        player_ship_->set_skill_bonuses(skill_bonuses_);
    }
}

void game::push_notice(const std::string& text) {
    notices_.push_back(notice_line { text, 4.0f });
    if (notices_.size() > 6) {
        notices_.erase(notices_.begin());
    }
}

void game::refresh_reputation_relations() {
    if (!active_scene_) {
        return;
    }
    active_scene_->apply_reputation(reputation_);
    hostiles_ = active_scene_->hostiles();
}

void game::notify_reputation_changes(const reputation_state& before) {
    bool any_changed = false;
    for (int i = 0; i < kFactionCount; i++) {
        const int delta = reputation_.standing[i] - before.standing[i];
        if (delta == 0) {
            continue;
        }
        any_changed = true;
        char text[96];
        snprintf(text, sizeof(text), "%s STANDING %+.1f",
                 faction_short_name(static_cast<faction_id>(i)),
                 delta / 10.0);
        push_notice(text);
    }
    if (any_changed) {
        refresh_reputation_relations();
        request_save();
    }
}

void game::draw_notices() const {
    if (notices_.empty()) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const int font = ui_scaled(14, s, 9);
    const int line_height = ui_scaled(20, s, 12);
    int y = ui_scaled(170, s, 70);
    for (const notice_line& line : notices_) {
        const float alpha = Clamp(line.remaining / 0.5f, 0.0f, 1.0f);
        const int width = MeasureText(line.text.c_str(), font);
        const int x = (window_.width() - width) / 2;
        const unsigned char shadow_alpha =
            static_cast<unsigned char>(160.0f * alpha);
        const unsigned char text_alpha =
            static_cast<unsigned char>(255.0f * alpha);
        DrawText(line.text.c_str(), x + 1, y + 1, font,
                 Color { 0, 0, 0, shadow_alpha });
        DrawText(line.text.c_str(), x, y, font,
                 Color { 120, 255, 180, text_alpha });
        y += line_height;
    }
}

float game::drone_control_range() const {
    constexpr float kBaseControlRange = 2000.0f;
    return kBaseControlRange * skill_bonuses_.drone_control_range_mult;
}

bool game::can_target_asteroid() const {
    if (player_ship_ && player_ship_->has_mining_weapon()) {
        return true;
    }
    if (player_ship_fleet_index_ >= 0
        && player_ship_fleet_index_ < fleet_.size()) {
        const player_ship_state& state = fleet_.at(player_ship_fleet_index_);
        if (player_fleet_drone_count(state, "mining_drone") > 0) {
            return true;
        }
    }
    for (const deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()
            && entry.entity->mining_drone()) {
            return true;
        }
    }
    return false;
}

bool game::is_floating_window(const modal_layer* layer) const {
    return layer == &target_list_ || layer == &hangar_ || layer == &market_
        || layer == &mission_ui_ || layer == &scanner_
        || layer == &player_info_ui_
        || layer == &clone_ui_ || layer == &repair_ui_
        || layer == &drones_ui_
        || layer == &ship_hold_ || layer == &dev_panel_;
}

player_ship_state* game::current_ship_state() {
    if (player_ship_fleet_index_ >= 0
        && player_ship_fleet_index_ < fleet_.size()) {
        return &fleet_.at(player_ship_fleet_index_);
    }
    return nullptr;
}

drone_window_context game::make_drone_context() {
    drone_window_context ctx;
    if (player_ship_state* state = current_ship_state()) {
        ctx.ship_state = state;
    }
    drone_view_.clear();
    for (const deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()) {
            drone_view_.push_back(entry.entity);
        }
    }
    ctx.deployed = &drone_view_;
    ctx.max_active = skill_bonuses_.max_active_drones;
    ctx.control_range = drone_control_range();
    ctx.mining_skill =
        skill_level(skills_, skill_mining_drone_operation) >= 1;
    if (player_ship_ && target_ && target_->kind() == target_kind::ship
        && target_->relation() == ship_relation::hostile
        && player_ship_->is_locked(target_)) {
        ctx.target_valid = true;
        ctx.target_distance = Vector3Distance(
            player_ship_->position(), target_->aim_point());
    }
    if (player_ship_ && target_ && target_->kind() == target_kind::asteroid) {
        ctx.mine_target_valid = true;
        ctx.mine_target_distance = Vector3Distance(
            player_ship_->position(), target_->aim_point());
    }
    return ctx;
}

repair_window_context game::make_repair_context() const {
    repair_window_context ctx;
    if (player_ship_fleet_index_ >= 0
        && player_ship_fleet_index_ < fleet_.size()) {
        ctx.ship = &fleet_.at(player_ship_fleet_index_);
    }
    if (player_ship_ && !player_ship_->destroyed()) {
        ctx.ship_name = player_ship_->ship_class().name;
        ctx.ship_current = player_ship_->health();
        ctx.ship_max = player_ship_->max_health();
    }
    ctx.station = dock_origin_scene_;
    ctx.drone_durability_mult = skill_bonuses_.drone_durability_mult;
    ctx.aurels = aurels_;
    return ctx;
}

bool game::repair_at_station() {
    if (!fitting_allowed()) {
        return false;
    }
    player_ship_state* state = current_ship_state();
    if (!state || !player_ship_) {
        return false;
    }
    const ship_durability maximum = player_ship_->max_health();
    const station_repair_quote quote = station_repair_quote_for(
        *state, player_ship_->health(), maximum,
        skill_bonuses_.drone_durability_mult);
    if (!quote.has_damage() || aurels_ < quote.cost) {
        return false;
    }
    aurels_ -= quote.cost;
    market_record_repair(market_book_, dock_origin_scene_,
                         player_ship_->ship_class().name, quote.cost);
    station_repair_apply(*state, maximum,
                         skill_bonuses_.drone_durability_mult);
    ship_runtime_state runtime = player_ship_->runtime_state();
    runtime.health = maximum;
    player_ship_->restore_runtime_state(runtime);
    sync_player_runtime();
    request_save();
    return true;
}

player_info_context game::player_info_ctx() const {
    player_info_context ctx;
    ctx.aurels = aurels_;
    ctx.market = &market_book_;
    ctx.ship_name = player_ship_ && !player_ship_->destroyed()
        ? player_ship_->ship_class().name : "UNKNOWN";
    if (active_scene_) {
        ctx.region = active_scene_->region_name();
        ctx.system = active_scene_->system_name();
        ctx.site = station_docked() ? "STATION"
                                    : active_scene_->site_name();
    }
    return ctx;
}

void game::launch_drones() {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || station_docked() || warp_.active()
        || docking_active() || fleet_.empty()) {
        return;
    }
    const ship_class_def& cls = player_ship_->ship_class();
    if (cls.drone_bay <= 0.0f || cls.drone_bandwidth <= 0.0f) {
        return;
    }
    if (player_ship_fleet_index_ < 0) {
        return;
    }
    const int max_active = skill_bonuses_.max_active_drones;
    if (max_active <= 0) {
        return;
    }
    const bool mining_unlocked =
        skill_level(skills_, skill_mining_drone_operation) >= 1;
    update_deployed_drones();
    int active = 0;
    float used_bandwidth = 0.0f;
    for (const deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()) {
            active++;
            used_bandwidth += entry.entity->def().bandwidth;
        }
    }
    player_ship_state* state_ptr = current_ship_state();
    if (!state_ptr) {
        return;
    }
    player_ship_state& state = *state_ptr;
    size_t index = 0;
    while (active < max_active && index < state.drones.size()) {
        const player_drone_state& candidate = state.drones[index];
        const drone_def* def = find_drone(candidate.drone_id.c_str());
        if (!def
            || (def->role == drone_role::mining && !mining_unlocked)
            || used_bandwidth + def->bandwidth
                > cls.drone_bandwidth + 1e-4f) {
            index++;
            continue;
        }
        const player_drone_state source = candidate;
        state.drones.erase(
            state.drones.begin() + static_cast<std::ptrdiff_t>(index));
        float size_mult = 1.0f;
        switch (def->size) {
        case drone_size::light:
            size_mult = skill_bonuses_.light_drone_damage_mult;
            break;
        case drone_size::medium:
            size_mult = skill_bonuses_.medium_drone_damage_mult;
            break;
        case drone_size::heavy:
            size_mult = skill_bonuses_.heavy_drone_damage_mult;
            break;
        }
        const float radius = cls.length * 0.5f + def->orbit_radius;
        const float angle =
            drone_orbit_phase_ + 0.7f * float(deployed_drones_.size());
        const Vector3 spawn_position = Vector3Add(
            player_ship_->position(),
            Vector3 { cosf(angle) * radius,
                      sinf(angle * 1.3f) * radius * 0.15f,
                      sinf(angle) * radius });
        drone& entity = active_scene_->spawn_drone(
            *def, *player_ship_, spawn_position, player_ship_->yaw_deg(),
            source.health,
            skill_bonuses_.drone_damage_mult * size_mult,
            skill_bonuses_.drone_speed_mult,
            skill_bonuses_.drone_durability_mult,
            drone_orbit_phase_,
            skill_bonuses_.mining_drone_yield_mult);
        drone_orbit_phase_ += 1.7f;
        deployed_drones_.push_back(deployed_drone { &entity, source });
        used_bandwidth += def->bandwidth;
        active++;
    }
}

void game::recall_all_drones() {
    update_deployed_drones();
    for (deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()) {
            entry.entity->order_recall();
        }
    }
}

void game::mine_drones() {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || !target_
        || target_->kind() != target_kind::asteroid
        || skill_level(skills_, skill_mining_drone_operation) < 1) {
        return;
    }
    asteroid_rock* rock = static_cast<asteroid_rock*>(target_);
    if (Vector3Distance(player_ship_->position(), rock->aim_point())
        > drone_control_range() + 1e-4f) {
        pending_mine_target_ = rock;
        player_ship_->order_approach(*rock);
        return;
    }
    issue_mine_orders(*rock);
}

void game::issue_mine_orders(asteroid_rock& rock) {
    update_deployed_drones();
    for (deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()
            && entry.entity->mining_drone()) {
            entry.entity->order_mine(rock);
        }
    }
    pending_mine_target_ = nullptr;
}

void game::update_pending_mine() {
    if (!pending_mine_target_) {
        return;
    }
    if (!started_ || in_pod_ || player_dead_ || !player_ship_
        || player_ship_->destroyed() || !active_scene_ || station_docked()
        || warp_.active() || docking_active()
        || target_ != pending_mine_target_
        || pending_mine_target_->destroyed()) {
        pending_mine_target_ = nullptr;
        return;
    }
    if (Vector3Distance(player_ship_->position(),
                        pending_mine_target_->aim_point())
        <= drone_control_range() + 1e-4f) {
        issue_mine_orders(*pending_mine_target_);
        return;
    }
    if (player_ship_->navigation_mode() == nav_mode::idle) {
        pending_mine_target_ = nullptr;
    }
}

void game::engage_drones() {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_) {
        return;
    }
    if (!target_ || target_->kind() != target_kind::ship
        || target_->relation() != ship_relation::hostile
        || !player_ship_->is_locked(target_)) {
        return;
    }
    if (Vector3Distance(player_ship_->position(), target_->aim_point())
        > drone_control_range() + 1e-4f) {
        return;
    }
    update_deployed_drones();
    ship* enemy = static_cast<ship*>(target_);
    for (deployed_drone& entry : deployed_drones_) {
        if (entry.entity && entry.entity->active_combatant()) {
            entry.entity->order_engage(*enemy);
        }
    }
}

void game::update_deployed_drones() {
    for (size_t i = 0; i < deployed_drones_.size();) {
        deployed_drone& entry = deployed_drones_[i];
        if (!entry.entity || entry.entity->destroyed()) {
            deployed_drones_.erase(
                deployed_drones_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (entry.entity->docked()) {
            if (player_ship_state* state = current_ship_state()) {
                entry.source.health = entry.entity->health();
                state->drones.push_back(entry.source);
            }
            deployed_drones_.erase(
                deployed_drones_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        i++;
    }
}

void game::recover_deployed_drones() {
    player_ship_state* state = current_ship_state();
    for (deployed_drone& entry : deployed_drones_) {
        if (!entry.entity) {
            continue;
        }
        if (!entry.entity->destroyed() && state) {
            entry.source.health = entry.entity->health();
            state->drones.push_back(entry.source);
        }
        entry.entity->abandon();
    }
    deployed_drones_.clear();
}

void game::lose_deployed_drones() {
    for (deployed_drone& entry : deployed_drones_) {
        if (entry.entity) {
            entry.entity->abandon();
        }
    }
    deployed_drones_.clear();
}

void game::toggle_star_map() {
    if (map_.visible()) {
        map_.close();
        return;
    }
    if (!started_ || warp_.active() || docking_active()
        || !active_scene_ || !player_ship_) {
        return;
    }
    const bool interior = active_scene_->id() == scene_id::station_interior;
    const scene_id map_site = interior ? dock_origin_scene_ : active_scene_->id();
    const grid_def& map_def = grid_def_for(map_site);
    std::vector<map_marker> map_markers;
    Vector3 map_focus = player_ship_->position();
    if (interior) {
        map_markers = map_def.markers;
        map_marker player;
        player.position = map_def.spawn;
        player.label = "PLAYER";
        player.kind = map_marker_kind::player;
        player.yaw_deg = map_def.spawn_yaw_deg;
        map_markers.push_back(player);
        map_focus = map_def.spawn;
    } else {
        map_markers = active_scene_->collect_map_markers();
        const int active_anomaly = anomaly_for_site(active_scene_->id());
        if (active_anomaly >= 0) {
            map_marker marker;
            marker.kind = map_marker_kind::star;
            if (active_scene_->has_star()) {
                marker.position =
                    anomaly_star_position(anomalies_, active_anomaly);
                marker.label = "STAR";
                map_markers.push_back(marker);
            } else if (active_scene_->has_black_hole()) {
                marker.position =
                    anomaly_black_hole_position(anomalies_, active_anomaly);
                marker.label = "BLACK HOLE";
                map_markers.push_back(marker);
            }
        }
    }
    append_anchor_map_markers(map_markers);
    append_anomaly_map_markers(map_markers);
    append_signal_map_markers(map_markers);
    map_.open(map_markers,
              map_focus,
              interior ? map_def.system : active_scene_->system_name(),
              interior ? map_def.site : active_scene_->site_name());
    menu_.set_show_menu(false);
    photo_mode_ = false;
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    hangar_.close();
    ship_hold_.close();    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    pick_armed_ = false;
    side_bar_.cancel_input();
}

void game::toggle_photo_mode() {
    if (!started_ || map_.visible() || menu_.get_show_menu()
        || docking_active()) {
        return;
    }
    photo_mode_ = !photo_mode_;
    if (photo_mode_) {
        anchor_menu_.close();
        close_ship_menu();
        station_menu_.close();
        pick_armed_ = false;
        side_bar_.cancel_input();
    }
}

void game::sync_player_runtime() {
    if (!player_ship_ || in_pod_ || fleet_.empty()) {
        return;
    }
    if (player_ship_fleet_index_ < 0
        || player_ship_fleet_index_ >= fleet_.size()) {
        return;
    }
    player_ship_state& state = fleet_.at(player_ship_fleet_index_);
    player_ship_->write_runtime_state(state.runtime);
    state.has_runtime = true;
}

void game::grant_starter_corvette(scene_id station) {
    if (fleet_.add_ship("corvette_glb", station)) {
        fleet_.set_active(fleet_.size() - 1);
        player_fleet_add_cargo(fleet_.active(), "probe_core", kStarterProbes);
    }
}

void game::init_fresh_progress() {
    fleet_ = player_fleet();
    station_storage_ = station_storage();
    const weapon_def* weapons = weapon_catalog();
    const int weapon_count = weapon_catalog_size();
    for (int i = 0; i < weapon_count; i++) {
        station_storage_.add_cargo(scene_id::station, weapons[i].id, 10);
    }
    const item_def* items = item_catalog();
    const int item_count = item_catalog_size();
    for (int i = 0; i < item_count; i++) {
        if (items[i].kind == item_kind::blueprint) {
            station_storage_.add_cargo(scene_id::station, items[i].id, 1);
        }
    }
    station_storage_.add_cargo(scene_id::station, "light_drone", 4);
    station_storage_.add_cargo(scene_id::station, "mining_drone", 4);
    aurels_ = 1000;
    manufacturing_ = {};
    market_state_init(market_book_);
    contract_state_init(contracts_);
    reputation_state_init(reputation_);
    clone_state_init(clone_);
    notices_.clear();
    mission_state_init(missions_);
    scan_state_init(scan_);
    anomaly_state_init(anomalies_, static_cast<uint32_t>(time(nullptr)));
    skill_state_init(skills_);
    skill_bonuses_ = skill_bonuses_for(skills_);
    site_states_.replace_sites({});
    probes_ = {};
    signal_anchor_indices_.clear();
    anomaly_anchor_indices_.clear();
    signal_anchor_scene_valid_ = false;
    signal_anchors_.clear();
    if (!fleet_.empty()) {
        player_fleet_add_cargo(fleet_.active(), "probe_core", kStarterProbes);
    }
}

bool game::can_save() const {
    return started_ && !in_pod_ && !player_dead_ && !death_dialog_.visible()
        && active_scene_ && !warp_.active()
        && (player_ship_ || station_docked());
}

bool game::build_save_file(save_file& file) const {
    if (!can_save()) {
        return false;
    }
    save_meta meta;
    meta.docked = station_docked();
    meta.scene = static_cast<uint16_t>(
        meta.docked ? dock_origin_scene_ : active_scene_->id());
    meta.dock_origin_scene = static_cast<uint16_t>(dock_origin_scene_);
    meta.dock_origin_region = dock_origin_region_;
    meta.dock_origin_system = dock_origin_system_;
    meta.active_ship = static_cast<uint32_t>(fleet_.active_index());
    meta.aurels = aurels_;
    if (!meta.docked && player_ship_) {
        const Vector3 position = player_ship_->position();
        meta.has_ship_pose = true;
        meta.ship_x = position.x;
        meta.ship_y = position.y;
        meta.ship_z = position.z;
        meta.ship_yaw_deg = player_ship_->yaw_deg();
    }
    meta.has_camera_orbit = true;
    meta.camera_distance = camera_.distance();
    meta.camera_yaw = camera_.yaw();
    meta.camera_pitch = camera_.pitch();
    meta.slot_name = active_slot_name_;
    if (fleet_.has_active()) {
        meta.ship_class = fleet_.active().class_id;
    }
    file.saved_at = static_cast<uint64_t>(time(nullptr));
    file.chunks.clear();
    file.chunks.push_back(save_encode_meta(meta));
    player_fleet save_fleet = fleet_;
    if (save_fleet.has_active()) {
        player_ship_state& active_ship = save_fleet.active();
        for (const deployed_drone& entry : deployed_drones_) {
            if (!entry.entity || entry.entity->destroyed()
                || entry.entity->docked()) {
                continue;
            }
            player_drone_state saved = entry.source;
            saved.health = entry.entity->health();
            active_ship.drones.push_back(std::move(saved));
        }
    }
    file.chunks.push_back(save_encode_fleet(save_fleet));
    file.chunks.push_back(save_encode_storage(station_storage_));
    file.chunks.push_back(save_encode_skills(skills_));
    file.chunks.push_back(save_encode_missions(missions_));
    file.chunks.push_back(save_encode_manufacturing(manufacturing_));
    file.chunks.push_back(save_encode_exploration(scan_, anomalies_));
    file.chunks.push_back(save_encode_site_states(site_states_));
    file.chunks.push_back(save_encode_market(market_book_));
    file.chunks.push_back(save_encode_contracts(contracts_));
    file.chunks.push_back(save_encode_reputation(reputation_));
    file.chunks.push_back(save_encode_clone(clone_));
    return true;
}

void game::set_save_button_text(const char* text) {
    if (save_button_) {
        save_button_->set_text(text);
    }
}

void game::launch_save_worker(bool manual) {
    save_file file;
    bool encoded = build_save_file(file);
    std::vector<uint8_t> bytes;
    if (encoded) {
        encoded = save_encode(file, bytes);
    }
    if (!encoded) {
        if (manual) {
            save_feedback_state_ = save_feedback::failed;
            save_feedback_seconds_ = 3.0f;
            set_save_button_text("save failed");
        }
        return;
    }
    const std::string path = save_slot_path(active_save_slot_);
    save_worker_done_ = false;
    save_worker_ok_ = false;
    save_worker_manual_ = manual;
    if (manual) {
        save_feedback_state_ = save_feedback::saving;
        save_feedback_seconds_ = 0.0f;
        set_save_button_text("saving...");
    }
    save_thread_ = std::thread([this, path, bytes = std::move(bytes)]() {
        const bool ok = save_write_file(path, bytes);
        save_worker_ok_ = ok;
        save_worker_done_ = true;
    });
}

void game::finish_save_worker() {
    if (!save_thread_.joinable()) {
        return;
    }
    save_thread_.join();
    const bool ok = save_worker_ok_.load();
    const bool manual = save_worker_manual_;
    save_worker_done_ = true;
    if (ok) {
        game_config::singleton().set_last_save_slot(active_save_slot_);
    }
    if (manual) {
        save_feedback_state_ =
            ok ? save_feedback::saved : save_feedback::failed;
        save_feedback_seconds_ = ok ? 1.5f : 3.0f;
        set_save_button_text(ok ? "saved" : "save failed");
    } else if (!ok) {
        save_feedback_state_ = save_feedback::failed;
        save_feedback_seconds_ = 3.0f;
    }
}

void game::poll_save_worker() {
    if (save_thread_.joinable() && save_worker_done_.load()) {
        finish_save_worker();
    }
}

void game::request_save() {
    poll_save_worker();
    if (save_thread_.joinable()) {
        return;
    }
    launch_save_worker(false);
}

void game::request_manual_save() {
    poll_save_worker();
    if (save_thread_.joinable()) {
        finish_save_worker();
    }
    launch_save_worker(true);
}

void game::join_save_worker() {
    if (save_thread_.joinable()) {
        save_thread_.join();
        save_worker_done_ = true;
    }
}

void game::draw_save_feedback() const {
    if (save_feedback_state_ == save_feedback::none) {
        return;
    }
    const char* text = "SAVED";
    Color color { 120, 255, 180, 255 };
    if (save_feedback_state_ == save_feedback::saving) {
        text = "SAVING...";
        color = Color { 0, 221, 255, 255 };
    } else if (save_feedback_state_ == save_feedback::failed) {
        text = "SAVE FAILED";
        color = Color { 255, 106, 90, 255 };
    }
    float alpha = 1.0f;
    if (save_feedback_state_ != save_feedback::saving) {
        alpha = Clamp(save_feedback_seconds_ / 0.4f, 0.0f, 1.0f);
    }
    if (alpha <= 0.001f) {
        return;
    }
    const float scale = ui_metrics_current().hud_scale;
    const int font = ui_scaled(13, scale, 10);
    const int margin = ui_scaled(20, scale, 12);
    const int text_width = MeasureText(text, font);
    const int x = window_.width() - margin - text_width;
    const int y = window_.height() - margin - font;
    DrawText(text, x + 1, y + 1, font, Fade(BLACK, alpha * 0.65f));
    DrawText(text, x, y, font, Fade(color, alpha));
}

bool game::load_saved_game(int slot) {
    if (slot < 0 || slot >= kSaveSlotCount) {
        return false;
    }
    save_file file;
    if (!save_read_slot_file(slot, file)) {
        return false;
    }
    const save_chunk* meta_chunk =
        save_find_chunk(file, static_cast<uint16_t>(save_chunk_id::meta));
    save_meta meta;
    if (!meta_chunk || !save_decode_meta(*meta_chunk, meta)) {
        return false;
    }
    if (meta.scene > static_cast<uint16_t>(scene_id::station_interior)
        || meta.dock_origin_scene
            > static_cast<uint16_t>(scene_id::station_interior)) {
        return false;
    }
    const save_chunk* fleet_chunk =
        save_find_chunk(file, static_cast<uint16_t>(save_chunk_id::fleet));
    player_fleet fresh_fleet;
    if (!fleet_chunk || !save_decode_fleet(*fleet_chunk, fresh_fleet)
        || fresh_fleet.empty()) {
        return false;
    }
    station_storage fresh_storage;
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::storage))) {
        if (!save_decode_storage(*chunk, fresh_storage)) {
            return false;
        }
    }
    skill_state fresh_skills;
    skill_state_init(fresh_skills);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::skills))) {
        if (!save_decode_skills(*chunk, fresh_skills)) {
            return false;
        }
    }
    mission_state fresh_missions;
    mission_state_init(fresh_missions);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::missions))) {
        if (!save_decode_missions(*chunk, fresh_missions)) {
            return false;
        }
    }
    manufacturing_state fresh_manufacturing;
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::manufacturing))) {
        if (!save_decode_manufacturing(*chunk, fresh_manufacturing)) {
            return false;
        }
    }
    scan_state fresh_scan;
    scan_state_init(fresh_scan);
    anomaly_state fresh_anomalies;
    anomaly_state_init(fresh_anomalies);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::exploration))) {
        if (!save_decode_exploration(*chunk, fresh_scan, fresh_anomalies)) {
            return false;
        }
    }
    site_state_store fresh_sites;
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::site_states))) {
        if (!save_decode_site_states(*chunk, fresh_sites)) {
            return false;
        }
    }
    market_state fresh_market;
    market_state_init(fresh_market);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::market))) {
        if (!save_decode_market(*chunk, fresh_market)) {
            return false;
        }
    }
    contract_state fresh_contracts;
    contract_state_init(fresh_contracts);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::contracts))) {
        if (!save_decode_contracts(*chunk, fresh_contracts)) {
            return false;
        }
    }
    reputation_state fresh_reputation;
    reputation_state_init(fresh_reputation);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::reputation))) {
        if (!save_decode_reputation(*chunk, fresh_reputation)) {
            return false;
        }
    }
    clone_state fresh_clone;
    clone_state_init(fresh_clone);
    if (const save_chunk* chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::clone))) {
        if (!save_decode_clone(*chunk, fresh_clone)) {
            return false;
        }
    }

    join_save_worker();
    active_save_slot_ = slot;
    active_slot_name_ = meta.slot_name;
    game_config::singleton().set_last_save_slot(slot);
    fleet_ = std::move(fresh_fleet);
    station_storage_ = std::move(fresh_storage);
    skills_ = fresh_skills;
    missions_ = fresh_missions;
    manufacturing_ = fresh_manufacturing;
    scan_ = fresh_scan;
    anomalies_ = fresh_anomalies;
    site_states_ = std::move(fresh_sites);
    market_book_ = std::move(fresh_market);
    contracts_ = std::move(fresh_contracts);
    reputation_ = fresh_reputation;
    clone_ = fresh_clone;
    notices_.clear();
    aurels_ = meta.aurels;
    probes_ = {};
    dock_origin_scene_ = static_cast<scene_id>(meta.dock_origin_scene);
    dock_origin_region_ = meta.dock_origin_region;
    dock_origin_system_ = meta.dock_origin_system;
    in_pod_ = false;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    fleet_.set_active(static_cast<int>(meta.active_ship));
    if (!meta.docked && !fleet_.has_active() && !fleet_.empty()) {
        fleet_.set_active(0);
    }
    apply_skill_bonuses();

    const uint64_t now = static_cast<uint64_t>(time(nullptr));
    const uint64_t elapsed = now > file.saved_at ? now - file.saved_at : 0;
    save_apply_offline(skills_, manufacturing_, elapsed,
                       implant_bonuses_for(clone_).training_speed_mult);
    save_apply_offline_sites(site_states_, elapsed);
    const uint32_t respawned_anomalies =
        anomaly_advance(anomalies_, static_cast<float>(elapsed));
    for (int i = 0; i < anomaly_definition_count(); i++) {
        if (respawned_anomalies & (1u << static_cast<unsigned int>(i))) {
            site_states_.for_site(anomaly_definitions()[i].site) = site_state {};
        }
    }
    market_advance(market_book_, station_storage_, aurels_, reputation_,
                   static_cast<double>(elapsed));
    contract_advance(contracts_, static_cast<float>(elapsed));
    apply_skill_bonuses();

    menu_.set_show_menu(false);
    map_.close();
    photo_mode_ = false;
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    station_panel_.set_visible(false);
    hangar_.close();
    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    ship_hold_.close();    dev_panel_.close();
    death_dialog_.close();
    side_bar_.cancel_input();
    pick_armed_ = false;
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    undocking_ = false;
    dock_phase_ = dock_phase::none;
    dock_timer_ = 0.0f;
    transition_amount_ = 0.0f;
    window_.get_transition_renderer().set_amount(0.0f);
    simulation_accumulator_ = 0.0;
    save_feedback_state_ = save_feedback::none;
    save_feedback_seconds_ = 0.0f;

    if (meta.docked) {
        enter_docked_scene();
    } else {
        docked_ = docked_berth::none;
        enter_scene(make_scene(static_cast<scene_id>(meta.scene),
                               fleet_.active(), &site_states_));
        if (meta.has_ship_pose && player_ship_) {
            player_ship_->set_position(
                Vector3 { meta.ship_x, meta.ship_y, meta.ship_z });
            player_ship_->set_yaw_deg(meta.ship_yaw_deg);
            camera_.set_target(player_ship_->position());
            camera_.update(0.0f, false);
        }
    }
    if (meta.has_camera_orbit) {
        camera_.set_orbit(meta.camera_distance, meta.camera_yaw,
                          meta.camera_pitch);
        camera_.update(0.0f, false);
    }
    return true;
}

void game::reset_to_new_game() {
    join_save_worker();
    save_delete_slot(active_save_slot_);
    active_slot_name_.clear();
    game_config::singleton().set_last_save_slot(active_save_slot_);
    init_fresh_progress();
    const grid_def& station = grid_def_for(scene_id::station);
    dock_origin_scene_ = scene_id::station;
    dock_origin_region_ = station.region;
    dock_origin_system_ = station.system;
    in_pod_ = false;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    menu_.set_show_menu(false);
    map_.close();
    photo_mode_ = false;
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    station_panel_.set_visible(false);
    hangar_.close();
    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    ship_hold_.close();    dev_panel_.close();
    death_dialog_.close();
    side_bar_.cancel_input();
    pick_armed_ = false;
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    undocking_ = false;
    dock_phase_ = dock_phase::none;
    dock_timer_ = 0.0f;
    transition_amount_ = 0.0f;
    window_.get_transition_renderer().set_amount(0.0f);
    simulation_accumulator_ = 0.0;
    enter_initial_scene();
}

void game::open_save_slots() {
    save_slots_.open(save_list_slots());
}

void game::refresh_save_slots() {
    save_slots_.set_slots(save_list_slots());
}

void game::refresh_continue_slot() {
    const int slot = game_config::singleton().get_last_save_slot();
    continue_save_slot_ = -1;
    continue_save_valid_ = false;
    if (slot < 0 || slot >= kSaveSlotCount) {
        return;
    }
    for (const save_slot_info& info : save_list_slots()) {
        if (info.index == slot && info.exists && info.valid) {
            continue_save_slot_ = slot;
            continue_save_valid_ = true;
            return;
        }
    }
}

void game::handle_slot_screen_action(const slot_screen_result& result) {
    switch (result.action) {
    case slot_screen_action::none:
        return;
    case slot_screen_action::back:
        save_slots_.close();
        return;
    case slot_screen_action::load:
        join_save_worker();
        if (load_saved_game(result.slot)) {
            started_ = true;
            save_slots_.close();
        } else {
            refresh_save_slots();
            refresh_continue_slot();
        }
        return;
    case slot_screen_action::new_game:
        join_save_worker();
        active_save_slot_ = std::clamp(
            result.slot, 0, kSaveSlotCount - 1);
        active_slot_name_.clear();
        reset_to_new_game();
        started_ = true;
        save_slots_.close();
        return;
    case slot_screen_action::delete_slot:
        join_save_worker();
        save_delete_slot(result.slot);
        if (result.slot == game_config::singleton().get_last_save_slot()) {
            game_config::singleton().set_last_save_slot(-1);
        }
        refresh_save_slots();
        refresh_continue_slot();
        return;
    case slot_screen_action::rename:
        join_save_worker();
        if (save_rename_slot(result.slot, result.name)) {
            if (result.slot == active_save_slot_) {
                active_slot_name_ = result.name;
            }
        }
        refresh_save_slots();
        refresh_continue_slot();
        return;
    }
}

void game::handle_player_ship_destroyed() {
    if (!player_ship_ || !active_scene_) {
        return;
    }
    lose_deployed_drones();
    probe_lose_all(probes_);
    static unsigned int roll_seed = 1;
    const ship_class_def& cls = player_ship_->ship_class();
    const Vector3 position = player_ship_->position();
    const float yaw = player_ship_->yaw_deg();

    std::vector<cargo_entry> loot;
    if (!fleet_.empty()) {
        const player_ship_state& state = fleet_.active();
        for (const cargo_entry& entry : state.cargo) {
            cargo_add(loot, entry.item_id.c_str(), entry.count);
        }
        for (const std::string& weapon_id : state.weapons) {
            if (!weapon_id.empty()) {
                cargo_add(loot, weapon_id.c_str(), 1);
            }
        }
    }
    std::vector<cargo_entry> salvage =
        roll_wreck_salvage(cls, roll_seed++);

    if (!fleet_.empty()) {
        fleet_.remove(fleet_.active_index());
    }
    if (!TextIsEqual(cls.id, "capsule")) {
        active_scene_->add_wreck(
            cls, position, yaw, std::move(loot), std::move(salvage));
    }

    const float offset = fmaxf(1.5f, cls.length * 0.12f);
    const Vector3 pod_position =
        Vector3Add(position, Vector3{ 0.0f, offset, 0.0f });
    ship& pod = active_scene_->spawn_player_pod(pod_position, yaw);
    player_ship_ = &pod;
    apply_skill_bonuses();
    in_pod_ = true;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    warp_.reset();
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;

    close_ship_menu();
    station_menu_.close();
    anchor_menu_.close();
    hangar_.close();
    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    ship_hold_.close();    side_bar_.cancel_input();
    clear_target();
    camera_.set_target(player_ship_->position());
    camera_.set_orbit_limits(
        camera_min_distance_for(player_ship_), kDefaultCameraMaxDistance,
        kDefaultCameraMinPitch, kDefaultCameraMaxPitch);
    combat_feed::singleton().set_player(player_ship_);
    TraceLog(LOG_INFO, "player ship destroyed: capsule ejected");
}

void game::respawn_at_clone_station() {
    if (!active_scene_) {
        return;
    }
    const scene_id station_scene = clone_station_valid(clone_.home_station)
        ? clone_.home_station
        : nearest_station_for(active_scene_->id());
    clone_clear_implants(clone_);
    const grid_def& def = grid_def_for(station_scene);
    dock_origin_scene_ = station_scene;
    dock_origin_region_ = def.region;
    dock_origin_system_ = def.system;
    fleet_.clear_active();
    apply_skill_bonuses();
    in_pod_ = false;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    death_dialog_.close();
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
    salvage_wreck_ = nullptr;
    salvage_remaining_ = 0.0f;
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    enter_docked_scene();
}

void game::perform_wreck_action(wreck& target, ship_action action) {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_) {
        return;
    }
    if (action != ship_action::loot && action != ship_action::salvage) {
        return;
    }
    const float distance =
        Vector3Distance(player_ship_->position(), target.aim_point());
    if (distance > kWreckInteractRange) {
        player_ship_->order_approach(target);
        pending_wreck_ = &target;
        pending_wreck_action_ = action;
        return;
    }
    if (action == ship_action::loot) {
        if (!target.has_cargo() || fleet_.empty()) {
            return;
        }
        std::vector<cargo_entry> items = target.take_cargo();
        add_cargo_entries(fleet_.active().cargo, items);
        loot_notice_timer_ = kLootNoticeSeconds;
        request_save();
        return;
    }
    if (salvage_wreck_) {
        return;
    }
    player_ship_->halt_navigation();
    salvage_wreck_ = &target;
    salvage_remaining_ = kSalvageSeconds;
    pending_wreck_ = nullptr;
    pending_wreck_action_ = ship_action::none;
}

void game::update_wreck_actions(float dt) {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()) {
        pending_wreck_ = nullptr;
        pending_wreck_action_ = ship_action::none;
        salvage_wreck_ = nullptr;
        salvage_remaining_ = 0.0f;
        return;
    }
    if (pending_wreck_) {
        if (pending_wreck_->destroyed()) {
            pending_wreck_ = nullptr;
            pending_wreck_action_ = ship_action::none;
        } else if (Vector3Distance(
                       player_ship_->position(),
                       pending_wreck_->aim_point()) <= kWreckInteractRange) {
            wreck* target = pending_wreck_;
            const ship_action action = pending_wreck_action_;
            pending_wreck_ = nullptr;
            pending_wreck_action_ = ship_action::none;
            perform_wreck_action(*target, action);
        } else if (player_ship_->navigation_mode() == nav_mode::idle) {
            pending_wreck_ = nullptr;
            pending_wreck_action_ = ship_action::none;
        }
    }
    if (salvage_wreck_) {
        if (salvage_wreck_->destroyed()) {
            salvage_wreck_ = nullptr;
            salvage_remaining_ = 0.0f;
            return;
        }
        const float distance = Vector3Distance(
            player_ship_->position(), salvage_wreck_->aim_point());
        if (distance > kWreckInteractRange * 1.35f) {
            salvage_wreck_ = nullptr;
            salvage_remaining_ = 0.0f;
            return;
        }
        salvage_remaining_ -= dt;
        if (salvage_remaining_ <= 0.0f) {
            std::vector<cargo_entry> items = salvage_wreck_->take_salvage();
            if (!fleet_.empty()) {
                add_cargo_entries(fleet_.active().cargo, items);
            }
            salvage_wreck_ = nullptr;
            salvage_remaining_ = 0.0f;
            request_save();
        }
    }
}

void game::perform_container_action(relic_container& target) {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || target.destroyed()) {
        return;
    }
    const float distance =
        Vector3Distance(player_ship_->position(), target.aim_point());
    if (distance > kWreckInteractRange) {
        player_ship_->order_approach(target);
        pending_container_ = &target;
        return;
    }
    if (hack_container_) {
        return;
    }
    player_ship_->halt_navigation();
    hack_container_ = &target;
    hack_remaining_ = kHackSeconds;
    pending_container_ = nullptr;
}

void game::update_container_actions(float dt) {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()) {
        pending_container_ = nullptr;
        hack_container_ = nullptr;
        hack_remaining_ = 0.0f;
        return;
    }
    if (pending_container_) {
        if (pending_container_->destroyed()) {
            pending_container_ = nullptr;
        } else if (Vector3Distance(
                       player_ship_->position(),
                       pending_container_->aim_point())
                   <= kWreckInteractRange) {
            relic_container* target = pending_container_;
            pending_container_ = nullptr;
            perform_container_action(*target);
        } else if (player_ship_->navigation_mode() == nav_mode::idle) {
            pending_container_ = nullptr;
        }
    }
    if (hack_container_) {
        if (hack_container_->destroyed()) {
            hack_container_ = nullptr;
            hack_remaining_ = 0.0f;
            return;
        }
        const float distance = Vector3Distance(
            player_ship_->position(), hack_container_->aim_point());
        if (distance > kWreckInteractRange * 1.35f) {
            hack_container_ = nullptr;
            hack_remaining_ = 0.0f;
            return;
        }
        hack_remaining_ -= dt;
        if (hack_remaining_ <= 0.0f) {
            std::vector<cargo_entry> items = hack_container_->take_loot();
            if (!fleet_.empty()) {
                add_cargo_entries(fleet_.active().cargo, items);
            }
            hack_container_ = nullptr;
            hack_remaining_ = 0.0f;
            request_save();
        }
    }
}

dev_panel_context game::build_dev_context() const {
    dev_panel_context ctx;
    ctx.reputation = &reputation_;
    ctx.clone = &clone_;
    ctx.storage = &station_storage_;
    ctx.fleet = &fleet_;
    ctx.market = &market_book_;
    ctx.contracts = &contracts_;
    ctx.skills = &skills_;
    ctx.scene = active_scene_.get();
    ctx.target = target_;
    ctx.player_ship = player_ship_;
    ctx.aurels = aurels_;
    ctx.dock_origin = dock_origin_scene_;
    ctx.docked = station_docked();
    ctx.in_pod = in_pod_;
    ctx.player_dead = player_dead_;
    return ctx;
}

void game::handle_dev_action(const dev_panel_result& action) {
    switch (action.action) {
    case dev_panel_action::goto_scene: {
        if (in_pod_ || player_dead_ || death_dialog_.visible()
            || !fleet_.has_active()
            || action.scene == scene_id::station_interior) {
            return;
        }
        pending_scene_.reset();
        pending_corridor_offset_ = {};
        undocking_ = false;
        dock_phase_ = dock_phase::none;
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        warp_.reset();
        enter_scene(make_scene(action.scene, fleet_.active(), &site_states_));
        break;
    }
    case dev_panel_action::reset_scene: {
        if (in_pod_ || player_dead_ || death_dialog_.visible()
            || !fleet_.has_active() || !active_scene_) {
            return;
        }
        const scene_id current = active_scene_->id();
        if (current == scene_id::station_interior) {
            return;
        }
        site_states_.for_site(current) = site_state {};
        pending_scene_.reset();
        pending_corridor_offset_ = {};
        undocking_ = false;
        dock_phase_ = dock_phase::none;
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        warp_.reset();
        enter_scene(make_scene(current, fleet_.active(), &site_states_));
        break;
    }
    case dev_panel_action::dock_at: {
        if (in_pod_ || player_dead_ || death_dialog_.visible()
            || !clone_station_valid(action.station)) {
            return;
        }
        const grid_def& def = grid_def_for(action.station);
        dock_origin_scene_ = action.station;
        dock_origin_region_ = def.region;
        dock_origin_system_ = def.system;
        pending_scene_.reset();
        pending_corridor_offset_ = {};
        undocking_ = false;
        dock_phase_ = dock_phase::none;
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        warp_.reset();
        enter_docked_scene();
        break;
    }
    case dev_panel_action::skip_economy: {
        if (action.seconds <= 0.0) {
            return;
        }
        const double seconds = std::min(action.seconds, 365.0 * 86400.0);
        market_advance(market_book_, station_storage_, aurels_, reputation_,
                       seconds);
        contract_advance(contracts_, static_cast<float>(seconds));
        save_apply_offline(
            skills_, manufacturing_, static_cast<uint64_t>(seconds),
            implant_bonuses_for(clone_).training_speed_mult);
        save_apply_offline_sites(site_states_,
                                 static_cast<uint64_t>(seconds));
        apply_skill_bonuses();
        request_save();
        break;
    }
    case dev_panel_action::step_simulation: {
        if (action.seconds <= 0.0 || death_dialog_.visible()) {
            return;
        }
        const int max_steps = 60 * 60;
        int steps = static_cast<int>(
            std::ceil(action.seconds / kSimulationStep));
        steps = std::clamp(steps, 1, max_steps);
        for (int i = 0; i < steps; i++) {
            simulate(kSimulationStep);
            if (death_dialog_.visible()) {
                break;
            }
        }
        break;
    }
    case dev_panel_action::set_standing: {
        if (!faction_valid(action.faction)) {
            return;
        }
        const int current = reputation_standing(reputation_, action.faction);
        const int delta = action.amount - current;
        if (delta == 0) {
            return;
        }
        const reputation_state before = reputation_;
        reputation_add(reputation_, action.faction, delta);
        notify_reputation_changes(before);
        break;
    }
    case dev_panel_action::set_aurels: {
        aurels_ = std::max(action.amount, 0);
        request_save();
        break;
    }
    case dev_panel_action::add_station_item:
    case dev_panel_action::remove_station_item: {
        if (!action.item_id || !find_item(action.item_id)
            || action.amount <= 0
            || (action.station != scene_id::station
                && action.station != scene_id::cygnus_relay)) {
            return;
        }
        const bool changed =
            action.action == dev_panel_action::add_station_item
            ? station_storage_.add_cargo(action.station, action.item_id,
                                         action.amount)
            : station_storage_.remove_cargo(action.station, action.item_id,
                                            action.amount);
        if (changed) {
            request_save();
        }
        break;
    }
    case dev_panel_action::add_ship_item: {
        if (!action.item_id || !find_item(action.item_id)
            || action.amount <= 0 || !fleet_.has_active()) {
            return;
        }
        if (player_fleet_add_cargo(fleet_.active(), action.item_id,
                                   action.amount)) {
            request_save();
        }
        break;
    }
    case dev_panel_action::add_drone: {
        if (!action.item_id || !fleet_.has_active()) {
            return;
        }
        if (player_fleet_add_drone(fleet_.active(), action.item_id)) {
            request_save();
        }
        break;
    }
    case dev_panel_action::set_skill_level: {
        if (action.index < 0 || action.index >= skill_definition_count()
            || action.index >= static_cast<int>(skills_.skills.size())) {
            return;
        }
        skills_.skills[action.index].level =
            std::clamp(action.level, 0, kSkillMaxLevel);
        skills_.skills[action.index].elapsed = 0.0f;
        apply_skill_bonuses();
        request_save();
        break;
    }
    case dev_panel_action::clone_install: {
        if (!action.implant_id || !station_docked()
            || !clone_station_valid(dock_origin_scene_)) {
            return;
        }
        if (clone_install(clone_, station_storage_, dock_origin_scene_,
                          action.implant_id)) {
            apply_skill_bonuses();
            request_save();
        }
        break;
    }
    case dev_panel_action::clone_remove: {
        if (!station_docked()
            || !clone_station_valid(dock_origin_scene_)) {
            return;
        }
        if (clone_remove(clone_, station_storage_, dock_origin_scene_,
                         action.slot)) {
            apply_skill_bonuses();
            request_save();
        }
        break;
    }
    case dev_panel_action::clone_update_home: {
        if (!station_docked()
            || !clone_station_valid(dock_origin_scene_)) {
            return;
        }
        if (clone_update_home(clone_, aurels_, dock_origin_scene_)) {
            request_save();
        }
        break;
    }
    case dev_panel_action::damage_player_ship: {
        if (!player_ship_ || player_ship_->destroyed()) {
            return;
        }
        const ship_durability& max = player_ship_->max_health();
        const float total = max.shield + max.armor + max.structure;
        const float pct = float(std::clamp(action.amount, 1, 100)) / 100.0f;
        player_ship_->take_damage(total * pct);
        break;
    }
    case dev_panel_action::kill_player_ship: {
        if (!player_ship_ || player_ship_->destroyed()) {
            return;
        }
        player_ship_->take_damage(1.0e9f);
        break;
    }
    case dev_panel_action::repair_player_ship: {
        if (!player_ship_ || player_ship_->destroyed()) {
            return;
        }
        const ship_durability& max = player_ship_->max_health();
        player_ship_->repair_shield(max.shield);
        player_ship_->repair_armor(max.armor);
        break;
    }
    case dev_panel_action::respawn_at_clone_station: {
        if (!in_pod_ && !player_dead_) {
            return;
        }
        respawn_at_clone_station();
        break;
    }
    case dev_panel_action::select_target: {
        if (!active_scene_) {
            return;
        }
        const auto& hostiles = active_scene_->hostiles();
        if (action.index < 0
            || action.index >= static_cast<int>(hostiles.size())) {
            return;
        }
        if (hostiles[action.index]) {
            set_target(hostiles[action.index]);
        }
        break;
    }
    case dev_panel_action::clear_target: {
        clear_target();
        break;
    }
    case dev_panel_action::kill_target: {
        if (!active_scene_) {
            return;
        }
        const auto& hostiles = active_scene_->hostiles();
        if (action.index < 0
            || action.index >= static_cast<int>(hostiles.size())) {
            return;
        }
        ship* unit = hostiles[action.index];
        if (unit && !unit->destroyed()) {
            unit->take_damage(1.0e9f);
        }
        break;
    }
    case dev_panel_action::spawn_friendly_ship:
    case dev_panel_action::spawn_hostile_ship: {
        if (!active_scene_ || !player_ship_ || in_pod_ || player_dead_
            || station_docked()) {
            return;
        }
        grid_scene* grid = dynamic_cast<grid_scene*>(active_scene_.get());
        if (!grid) {
            return;
        }
        const bool friendly =
            action.action == dev_panel_action::spawn_friendly_ship;
        grid_ship_spec spec;
        spec.ship_class = "corvette_glb";
        spec.weapons = { "pulse_laser_s", "pulse_laser_s", "autocannon_s" };
        spec.relation = friendly ? ship_relation::friendly
                                 : ship_relation::hostile;
        spec.faction = friendly ? faction_id::verge : faction_id::marauders;
        spec.auto_engage = true;
        spec.aim_at_player = !friendly;
        spec.ai_behavior = ship_ai_behavior::orbit;

        const Vector3 forward = Vector3Transform(
            Vector3 { 0.0f, 0.0f, -1.0f },
            MatrixRotateY(player_ship_->yaw_deg() * DEG2RAD));
        const Vector3 right = Vector3Normalize(
            Vector3CrossProduct(forward, Vector3 { 0.0f, 1.0f, 0.0f }));
        const float distance = std::max(
            300.0f, player_ship_->ship_class().length * 2.0f + 200.0f);
        const int slot = static_cast<int>(active_scene_->ships().size()) % 5;
        spec.position = Vector3Add(
            Vector3Add(player_ship_->position(),
                       Vector3Scale(forward, distance)),
            Vector3Scale(right, (slot - 2) * 60.0f));
        spec.yaw_deg = player_ship_->yaw_deg() + 180.0f;
        if (!grid->spawn_ship(spec)) {
            return;
        }
        refresh_reputation_relations();
        break;
    }
    case dev_panel_action::manual_save: {
        request_manual_save();
        break;
    }
    case dev_panel_action::none:
        break;
    }
}

void game::handle_input() {
    auto& config = game_config::singleton();

    if (return_to_title_pending_) {
        return_to_title_pending_ = false;
        return_to_title();
    }

    if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)
        && !IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        modals_.release_pointer();
    }

    if (player_dead_ || death_dialog_.visible()) {
        const death_dialog_action action = death_dialog_.update();
        if (action == death_dialog_action::respawn) {
            respawn_at_clone_station();
        } else if (action == death_dialog_action::quit_to_title) {
            death_dialog_.close();
            return_to_title();
        }
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (!started_ && save_slots_.visible()) {
            save_slots_.cancel_input();
            save_slots_.handle_escape();
        } else if (photo_mode_) {
            photo_mode_ = false;
        } else if (!modals_.escape()) {
            if (menu_.get_show_menu()) {
                menu_.set_show_menu(false);
            } else {
                open_settings(started_ ? settings_context::in_game
                                       : settings_context::title);
            }
        }
    }
    const bool market_typing = market_.typing();
    if (!market_typing && IsKeyPressed(KEY_M)) {
        toggle_star_map();
    }
    if (!market_typing && IsKeyPressed(KEY_F1)) {
        config.set_enable_debug_hud(!config.get_enable_debug_hud());
        anchor_menu_.close();
        close_ship_menu();
        station_menu_.close();
    }
    if (!market_typing && IsKeyPressed(KEY_F2)) {
        config.set_enable_target_list(!config.get_enable_target_list());
        anchor_menu_.close();
        close_ship_menu();
        station_menu_.close();
    }
    if (!market_typing && IsKeyPressed(KEY_F3)) {
        if (dev_panel_.visible()) {
            dev_panel_.close();
        } else {
            dev_panel_.open();
        }
        anchor_menu_.close();
        close_ship_menu();
        station_menu_.close();
    }
    if (!market_typing && IsKeyPressed(KEY_P)) {
        toggle_photo_mode();
    }

    const bool docked = station_docked();

    debug_window_.set_visible(config.get_enable_debug_hud());
    target_list_.set_visible(
        config.get_enable_target_list() && !docked);

    input_.hide_mouse();
    weapon_rack_.set_layout(status_.bounds(), target_card_bounds(),
                            docked ? nullptr : player_ship_);

    if (map_.visible()) {
        side_bar_.cancel_input();
        const star_map_result map_action =
            map_.update_input(window_.width(), window_.height());
        if (map_action.action == star_map_action::warp_site) {
            map_.close();
            if (station_docked()) {
                push_notice("WARP UNAVAILABLE WHILE DOCKED");
            } else {
                warp_to_site(map_action.destination);
            }
        } else if (map_action.action == star_map_action::warp_signal) {
            map_.close();
            if (station_docked()) {
                push_notice("WARP UNAVAILABLE WHILE DOCKED");
            } else {
                warp_to_signal(map_action.signal_index);
            }
        }
        return;
    }

    if (!started_ || photo_mode_ || docking_active()) {
        side_bar_.cancel_input();
    }

    if (!started_) {
        if (!menu_.get_show_menu()) {
            if (save_slots_.visible()) {
                handle_slot_screen_action(save_slots_.update());
            } else {
                start_screen_.set_continue_available(continue_save_valid_);
                switch (start_screen_.update()) {
                case start_action::continue_game:
                    if (continue_save_valid_ && continue_save_slot_ >= 0) {
                        join_save_worker();
                        if (load_saved_game(continue_save_slot_)) {
                            started_ = true;
                            save_slots_.close();
                        } else {
                            refresh_continue_slot();
                        }
                    }
                    break;
                case start_action::play:
                    open_save_slots();
                    break;
                case start_action::settings:
                    open_settings(settings_context::title);
                    break;
                case start_action::quit:
                    config.set_should_exit(true);
                    break;
                case start_action::none:
                    break;
                }
            }
        } else {
            start_screen_.cancel_input();
            save_slots_.cancel_input();
        }
    } else {
        const mouse_routing routing = route_mouse();
        refresh_signal_anchors();
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)
            && !modals_.pointer_capture()
            && !photo_mode_ && !menu_.get_show_menu()
            && !docking_active() && active_scene_) {
            modal_layer* top = modals_.top_pointer_layer();
            if (top && is_floating_window(top)) {
                modals_.raise_before(*top, debug_window_);
                modals_.capture_pointer(*top);
            }
        }
        switch (side_bar_.update(routing.hud_buttons)) {
        case side_bar_action::player_info:
            if (!menu_.get_show_menu()) {
                if (player_info_ui_.visible()) {
                    player_info_ui_.close();
                } else {
                    player_info_ui_.open();
                    anchor_menu_.close();
                    close_ship_menu();
                    station_menu_.close();
                }
                pick_armed_ = false;
            }
            break;
        case side_bar_action::map:
            toggle_star_map();
            break;
        case side_bar_action::scan:
            if (!docked) {
                if (scanner_.visible()) {
                    scanner_.close();
                } else {
                    scanner_.open();
                    anchor_menu_.close();
                    close_ship_menu();
                    station_menu_.close();
                }
                pick_armed_ = false;
            }
            break;
        case side_bar_action::grid:
            if (!docked) {
                config.set_enable_grid_draw(!config.get_enable_grid_draw());
            }
            break;
        case side_bar_action::targets:
            if (!docked) {
                config.set_enable_target_list(!config.get_enable_target_list());
            }
            break;
        case side_bar_action::drones:
            if (!docked && !in_pod_) {
                if (drones_ui_.visible()) {
                    drones_ui_.close();
                } else {
                    drones_ui_.open();
                    anchor_menu_.close();
                    close_ship_menu();
                    station_menu_.close();
                }
                pick_armed_ = false;
            }
            break;
        case side_bar_action::hold:
            if (!menu_.get_show_menu() && !in_pod_ && fleet_.has_active()) {
                if (ship_hold_.visible()) {
                    ship_hold_.close();
                } else {
                    ship_hold_.open(
                        "INVENTORY",
                        ship_hold_subtitle(fleet_.active()).c_str());
                    if (active_scene_) {
                        const std::string station_sub =
                            std::string(active_scene_->system_name())
                            + "  /  " + active_scene_->region_name();
                        ship_hold_.set_station_subtitle(station_sub.c_str());
                    }
                    anchor_menu_.close();
                    close_ship_menu();
                    station_menu_.close();
                }
                pick_armed_ = false;
            }
            break;
        case side_bar_action::photo:
            toggle_photo_mode();
            break;
        case side_bar_action::menu:
            open_settings(settings_context::in_game);
            break;
        case side_bar_action::none:
            break;
        }

        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) && !modals_.right_click()) {
            const Vector2 mouse = GetMousePosition();
            if (routing.anchor_menu && active_scene_) {
                active_anchor_ = nullptr;
                const Ray ray = GetScreenToWorldRayEx(
                    mouse, camera_.get_camera(), window_.width(),
                    window_.height());
                ship* hit = player_ship_ && !player_ship_->destroyed()
                    ? raycast_ship(ray, active_scene_->ships())
                    : nullptr;
                wreck* wreck_hit = nullptr;
                relic_container* container_hit = nullptr;
                asteroid_rock* asteroid_hit = nullptr;
                if (!hit && player_ship_ && !player_ship_->destroyed()) {
                    wreck_hit = raycast_wreck(ray, active_scene_->wrecks());
                    if (!wreck_hit) {
                        container_hit = raycast_container(
                            ray, active_scene_->containers());
                    }
                    if (!wreck_hit && !container_hit) {
                        asteroid_hit = raycast_asteroid(
                            ray, active_scene_->asteroids());
                    }
                    if (!wreck_hit && !container_hit && !asteroid_hit
                        && target_ && !target_->destroyed()
                        && marker_.contains(
                            camera_, window_.width(), window_.height(),
                            *target_,
                            player_ship_->lock_progress(target_), mouse)) {
                        switch (target_->kind()) {
                        case target_kind::ship:
                            hit = static_cast<ship*>(target_);
                            break;
                        case target_kind::wreck:
                            wreck_hit = static_cast<wreck*>(target_);
                            break;
                        case target_kind::container:
                            container_hit =
                                static_cast<relic_container*>(target_);
                            break;
                        case target_kind::asteroid:
                            asteroid_hit =
                                static_cast<asteroid_rock*>(target_);
                            break;
                        default:
                            break;
                        }
                    }
                }
                if (hit || wreck_hit || container_hit || asteroid_hit) {
                    station_menu_.close();
                    if (wreck_hit) {
                        menu_target_ = static_cast<targetable*>(wreck_hit);
                        ship_menu_.open(mouse, window_.width(),
                                        window_.height(), target_kind::wreck,
                                        wreck_hit->has_cargo());
                    } else if (container_hit) {
                        menu_target_ = static_cast<targetable*>(container_hit);
                        ship_menu_.open(mouse, window_.width(),
                                        window_.height(),
                                        target_kind::container);
                    } else {
                        menu_target_ = asteroid_hit
                            ? static_cast<targetable*>(asteroid_hit)
                            : static_cast<targetable*>(hit);
                        ship_menu_.open(mouse, window_.width(),
                                        window_.height());
                    }
                } else if (active_scene_->hits_station(ray)) {
                    close_ship_menu();
                    anchor_menu_.close();
                    active_anchor_ = nullptr;
                    Vector3 dock_position {};
                    Vector3 dock_forward {};
                    if (active_scene_->station_dock_exit(
                            dock_position, dock_forward)) {
                        station_menu_.open(mouse, window_.width(),
                                           window_.height());
                    } else {
                        station_menu_.close();
                    }
                } else {
                    station_menu_.close();
                    bool anchor_hit = false;
                    for (const warp_anchor& anchor : active_scene_->anchors()) {
                        if (anchor.hit_test(camera_, window_.width(),
                                            window_.height(), mouse)) {
                            active_anchor_ = &anchor;
                            anchor_menu_.open(mouse, window_.width(),
                                              window_.height());
                            anchor_hit = true;
                            break;
                        }
                    }
                    if (!anchor_hit) {
                        for (const auto& anchor : signal_anchors_) {
                            if (anchor && anchor->hit_test(
                                    camera_, window_.width(),
                                    window_.height(), mouse)) {
                                active_anchor_ = anchor.get();
                                anchor_menu_.open(mouse, window_.width(),
                                                  window_.height());
                                break;
                            }
                        }
                    }
                }
            }
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            press_position_ = GetMousePosition();
            const int mouse_x = int(press_position_.x);
            const int mouse_y = int(press_position_.y);
            const bool over_target_locks = routing.world_pick
                && target_locks_.contains(mouse_x, mouse_y);
            target_lock_pressed_ = over_target_locks;
            pick_armed_ = routing.world_pick
                && !status_.contains(mouse_x, mouse_y)
                && !(target_uses_status_card()
                     && target_status_.contains(mouse_x, mouse_y))
                && !over_target_locks;

            if (pick_armed_) {
                const double now = GetTime();
                const bool double_click = last_pick_time_ >= 0.0
                    && now - last_pick_time_ <= 0.30
                    && Vector2Distance(last_pick_position_, press_position_) <= 6.0f;
                last_pick_time_ = now;
                last_pick_position_ = press_position_;
                if (double_click) {
                    pick_armed_ = false;
                    last_pick_time_ = -1.0;
                    issue_double_click_order();
                }
            } else {
                last_pick_time_ = -1.0;
            }
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            const Vector2 release_position = GetMousePosition();
            if (target_lock_pressed_
                && !warp_.active() && !menu_.get_show_menu()
                && !map_.visible()
                && Vector2Distance(press_position_, release_position) < 4.0f) {
                if (targetable* picked = target_locks_.target_at(
                        int(release_position.x), int(release_position.y))) {
                    set_target(picked);
                }
            }
            if (pick_armed_ && Vector2Distance(press_position_, release_position) < 4.0f) {
                select_target_at_mouse();
            }
            pick_armed_ = false;
            target_lock_pressed_ = false;
        }

        switch (anchor_menu_.update()) {
        case anchor_action::align_to:
            if (active_anchor_ && player_ship_) {
                if (warp_.start_alignment(
                        *player_ship_, active_anchor_->position(), false,
                        active_anchor_->destination())) {
                    player_ship_->halt_navigation();
                    pending_scene_.reset();
                    pending_corridor_offset_ = {};
                }
            }
            break;
        case anchor_action::warp_to:
            if (active_anchor_ && player_ship_) {
                const scene_id destination = active_anchor_->destination();
                if (warp_.start_alignment(
                        *player_ship_, active_anchor_->position(), true,
                        destination)) {
                    player_ship_->halt_navigation();
                    prepare_pending_scene(
                        destination,
                        warp_driver::corridor_end_position(
                            player_ship_->position(), active_anchor_->position()));
                }
            }
            break;
        case anchor_action::none:
            break;
        }

        if (station_menu_.update() == station_action::dock) {
            start_docking_request();
        }

        if (station_panel_.visible() && !docking_active()
            && !modals_.pointer_claimed_above(station_panel_)) {
            const station_panel_action panel_action = station_panel_.update();
            if (panel_action == station_panel_action::hangar) {
                hangar_.open(station_panel_.bounds());
            } else if (panel_action == station_panel_action::market) {
                market_ensure_station(market_book_, dock_origin_scene_);
                market_.open(station_panel_.bounds());
            } else if (panel_action == station_panel_action::mission) {
                mission_ui_.open(station_panel_.bounds());
            } else if (panel_action == station_panel_action::clone) {
                clone_ui_.open(station_panel_.bounds());
            } else if (panel_action == station_panel_action::repair) {
                repair_ui_.open(station_panel_.bounds());
            } else if (panel_action == station_panel_action::undock) {
                start_undocking();
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(hangar_)
            && hangar_.visible() && !docking_active()) {
            const hangar_window_result hangar_action =
                hangar_.update(fleet_, station_storage_, skills_,
                               dock_origin_scene_, station_panel_.bounds());
            if (hangar_action.action == hangar_window_action::select_ship) {
                switch_active_ship(hangar_action.ship_index);
            } else if (hangar_action.action == hangar_window_action::fit_weapon) {
                fit_weapon(hangar_action.slot_index, hangar_action.weapon_id);
            } else if (hangar_action.action == hangar_window_action::clear_slot) {
                clear_slot(hangar_action.slot_index);
            } else if (hangar_action.action == hangar_window_action::load_drone
                       && hangar_action.drone_id) {
                if (station_storage_.transfer_drones_to_bay(
                        dock_origin_scene_, fleet_,
                        hangar_action.drone_id, 1)) {
                    request_save();
                }
            } else if (hangar_action.action == hangar_window_action::unload_drone
                       && hangar_action.drone_id) {
                if (station_storage_.transfer_drones_from_bay(
                        dock_origin_scene_, fleet_,
                        hangar_action.drone_id, 1)) {
                    request_save();
                }
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(market_)
            && market_.visible() && !docking_active()) {
            const market_window_result market_action = market_.update(
                station_storage_, manufacturing_, market_book_, contracts_,
                reputation_, dock_origin_scene_, aurels_,
                station_panel_.bounds());
            bool market_changed = false;
            const std::string market_item =
                market_action.item_id ? market_action.item_id : "";
            switch (market_action.action) {
            case market_window_action::trade_now:
                market_changed = market_trade_now(
                    market_book_, station_storage_, aurels_,
                    dock_origin_scene_, market_item.c_str(),
                    market_action.side, market_action.quantity, reputation_);
                break;
            case market_window_action::place_order:
                market_changed = market_place_order(
                    market_book_, station_storage_, aurels_,
                    dock_origin_scene_, market_item.c_str(),
                    market_action.side, market_action.price,
                    market_action.quantity, reputation_);
                break;
            case market_window_action::cancel_order:
                market_changed = market_cancel_order(
                    market_book_, station_storage_, aurels_,
                    dock_origin_scene_, market_action.order_id);
                break;
            case market_window_action::contract_accept:
                market_changed = contract_accept(
                    contracts_, station_storage_, aurels_, reputation_,
                    dock_origin_scene_, market_action.contract_index);
                break;
            case market_window_action::contract_complete: {
                const reputation_state before = reputation_;
                market_changed = contract_complete(
                    contracts_, station_storage_, aurels_, reputation_,
                    dock_origin_scene_, market_action.contract_index);
                if (market_changed) {
                    notify_reputation_changes(before);
                }
                break;
            }
            case market_window_action::refine:
                refinery_refine_all(
                    station_storage_, dock_origin_scene_,
                    market_item.c_str());
                break;
            case market_window_action::manufacture_start:
                manufacturing_start(
                    manufacturing_, station_storage_, dock_origin_scene_,
                    market_item.c_str());
                break;
            case market_window_action::manufacture_claim:
                manufacturing_claim(
                    manufacturing_, station_storage_, dock_origin_scene_,
                    &fleet_);
                break;
            case market_window_action::none:
                break;
            }
            if (market_action.action != market_window_action::none
                || market_changed) {
                request_save();
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(mission_ui_)
            && mission_ui_.visible() && !docking_active()) {
            const mission_window_result mission_action = mission_ui_.update(
                missions_, station_storage_, reputation_,
                station_panel_.bounds());
            if (mission_action.action == mission_window_action::accept) {
                if (mission_accept(missions_, mission_action.index,
                                   reputation_)) {
                    request_save();
                }
            } else if (mission_action.action == mission_window_action::claim) {
                const reputation_state before = reputation_;
                if (mission_claim(missions_, mission_action.index,
                                  station_storage_, aurels_,
                                  dock_origin_scene_, reputation_)) {
                    notify_reputation_changes(before);
                    request_save();
                }
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(player_info_ui_)
            && player_info_ui_.visible() && !docking_active()) {
            const player_info_result info_action = player_info_ui_.update(
                skills_, clone_, player_info_ctx());
            bool skills_changed = false;
            if (info_action.action == player_info_action::train_skill) {
                skills_changed = skill_start_training(
                    skills_, info_action.skill_index);
            } else if (info_action.action == player_info_action::queue_skill) {
                skills_changed = skill_queue_add(
                    skills_, info_action.skill_index);
            } else if (info_action.action
                       == player_info_action::dequeue_skill) {
                skills_changed = skill_queue_remove(
                    skills_, info_action.skill_index);
            }
            if (skills_changed) {
                request_save();
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(clone_ui_)
            && clone_ui_.visible() && !docking_active()) {
            const clone_window_result clone_action = clone_ui_.update(
                clone_, station_storage_, dock_origin_scene_, aurels_,
                station_panel_.bounds());
            bool clone_changed = false;
            if (clone_action.action == clone_window_action::install
                && clone_action.implant_id) {
                clone_changed = clone_install(
                    clone_, station_storage_, dock_origin_scene_,
                    clone_action.implant_id);
            } else if (clone_action.action == clone_window_action::remove) {
                clone_changed = clone_remove(
                    clone_, station_storage_, dock_origin_scene_,
                    clone_action.slot);
            } else if (clone_action.action == clone_window_action::update_home) {
                clone_changed = clone_update_home(
                    clone_, aurels_, dock_origin_scene_);
            }
            if (clone_changed) {
                apply_skill_bonuses();
                request_save();
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(repair_ui_)
            && repair_ui_.visible() && !docking_active()) {
            const repair_window_result repair_action = repair_ui_.update(
                make_repair_context(), station_panel_.bounds());
            if (repair_action.action == repair_window_action::repair) {
                repair_at_station();
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(scanner_)
            && scanner_.visible() && !docking_active() && !warp_.active()
            && active_scene_) {
            const char* system = active_scene_->system_name();
            scanner_probe_info probe_info;
            probe_info.in_space = probes_.in_space;
            if (player_ship_state* state = current_ship_state()) {
                probe_info.in_cargo =
                    player_fleet_cargo_count(*state, "probe_core");
            }
            const scanner_window_result scan_action =
                scanner_.update(scan_, anomalies_, probe_info, system);
            switch (scan_action.action) {
            case scanner_action::scan:
                if (probes_.in_space > 0) {
                    scan_start_cycle(scan_, scan_action.index, system);
                }
                break;
            case scanner_action::warp:
                warp_to_signal(scan_action.index);
                break;
            case scanner_action::warp_anomaly:
                if (scan_action.index >= 0
                    && scan_action.index < anomaly_definition_count()) {
                    warp_to_site(
                        anomaly_definitions()[scan_action.index].site);
                }
                break;
            case scanner_action::launch_probe:
                launch_probe();
                break;
            case scanner_action::recall_probes:
                recall_probes();
                break;
            case scanner_action::none:
                break;
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(drones_ui_)
            && drones_ui_.visible() && !docking_active() && !warp_.active()
            && active_scene_) {
            const drone_window_result drone_action =
                drones_ui_.update(make_drone_context());
            if (drone_action.action == drone_window_action::launch) {
                launch_drones();
            } else if (drone_action.action == drone_window_action::recall_all) {
                recall_all_drones();
            } else if (drone_action.action == drone_window_action::mine) {
                mine_drones();
            } else if (drone_action.action == drone_window_action::engage) {
                engage_drones();
            }
        }
        const bool can_transfer = !photo_mode_ && !menu_.get_show_menu()
            && station_docked() && !docking_active();
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(ship_hold_)
            && ship_hold_.visible()
            && !in_pod_ && fleet_.has_active()) {
            const bool station_open = station_docked();
            const std::vector<cargo_entry>* station_items = station_open
                ? &station_storage_.cargo(dock_origin_scene_) : nullptr;
            const cargo_window_result hold_action = ship_hold_.update(
                fleet_.active().cargo, station_items, can_transfer);
            if (hold_action.transferred && hold_action.item_id) {
                const std::string item_id = hold_action.item_id;
                if (hold_action.direction == cargo_transfer::to_station) {
                    station_storage_.transfer_from_ship(
                        dock_origin_scene_, fleet_.active(),
                        item_id.c_str(), hold_action.count);
                } else if (hold_action.direction
                           == cargo_transfer::to_ship) {
                    station_storage_.transfer_to_ship(
                        dock_origin_scene_, fleet_.active(),
                        item_id.c_str(), hold_action.count);
                }
            }
        }
        if (!photo_mode_ && !menu_.get_show_menu()
            && !modals_.pointer_claimed_above(dev_panel_)
            && dev_panel_.visible() && !docking_active()) {
            const dev_panel_result dev_action =
                dev_panel_.update(build_dev_context());
            if (dev_action.action != dev_panel_action::none) {
                handle_dev_action(dev_action);
            }
        }

        const ship_action action = ship_menu_.update();
        if (action != ship_action::none && menu_target_ && player_ship_) {
            if (menu_target_->kind() == target_kind::ship
                && menu_target_->relation() == ship_relation::hostile) {
                set_target(menu_target_);
            } else if (menu_target_->kind() == target_kind::asteroid) {
                set_target(menu_target_);
            }
            switch (action) {
            case ship_action::approach:
                player_ship_->order_approach(*menu_target_);
                break;
            case ship_action::orbit:
                player_ship_->order_orbit(*menu_target_);
                break;
            case ship_action::keep_at_range:
                player_ship_->order_keep_at_range(*menu_target_);
                break;
            case ship_action::align_to:
                player_ship_->order_align_to(*menu_target_);
                break;
            case ship_action::loot:
            case ship_action::salvage:
                if (menu_target_->kind() == target_kind::wreck) {
                    set_target(menu_target_);
                    perform_wreck_action(
                        *static_cast<wreck*>(menu_target_), action);
                }
                break;
            case ship_action::hack:
                if (menu_target_->kind() == target_kind::container) {
                    perform_container_action(
                        *static_cast<relic_container*>(menu_target_));
                }
                break;
            case ship_action::none:
                break;
            }
        }
        if (!ship_menu_.visible()) {
            menu_target_ = nullptr;
        }

        if (player_ship_ && !player_ship_->destroyed() && !warp_.active()
            && !docking_active() && !market_typing
            && !menu_.get_show_menu() && !anchor_menu_.visible()
            && !ship_menu_.visible() && !station_menu_.visible()) {
            const bool has_target = target_ != nullptr
                && !target_->destroyed();
            if (has_target && IsKeyPressed(KEY_Q)) {
                player_ship_->order_approach(*target_);
            }
            if (has_target && IsKeyPressed(KEY_R)) {
                player_ship_->order_keep_at_range(*target_);
            }
            if (has_target && IsKeyPressed(KEY_A)) {
                player_ship_->order_align_to(*target_);
            }
            if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))
                && IsKeyPressed(KEY_SPACE)) {
                player_ship_->order_stop();
            }
        }
    }
}

void game::update(float dt) {
    auto& config = game_config::singleton();
    poll_save_worker();
    for (size_t i = 0; i < notices_.size();) {
        notices_[i].remaining -= dt;
        if (notices_[i].remaining <= 0.0f) {
            notices_.erase(notices_.begin() + i);
        } else {
            i++;
        }
    }
    if (save_feedback_seconds_ > 0.0f) {
        save_feedback_seconds_ = fmaxf(0.0f, save_feedback_seconds_ - dt);
        if (save_feedback_seconds_ <= 0.0f
            && save_feedback_state_ != save_feedback::saving) {
            save_feedback_state_ = save_feedback::none;
            set_save_button_text("save game");
        }
    }
    if (dock_denied_timer_ > 0.0f) {
        dock_denied_timer_ = fmaxf(0.0f, dock_denied_timer_ - dt);
    }
    if (loot_notice_timer_ > 0.0f) {
        loot_notice_timer_ = fmaxf(0.0f, loot_notice_timer_ - dt);
    }
    window_.set_bloom_enabled(config.get_enable_bloom());
    window_.set_fxaa_enabled(config.get_enable_fxaa());
    window_.set_ssaa_factor(config.get_ssaa_scale() / 100.0f);
    if (!menu_.get_show_menu() && !map_.visible()) {
        advance_docking(dt);
    }

    if (!started_) {
        if (player_ship_) {
            camera_.set_target(player_ship_->position());
        }
        camera_.update(dt, false);
        lighting_system::instance().set_view_position(camera_.position());

        const Vector3 cam_forward = camera_.forward();
        auto& warp = window_.get_warp_renderer();
        warp.set_view_direction(cam_forward);
        warp.set_fov_y(camera_.fovy());
        return;
    }

    if (death_dialog_.visible()) {
        simulation_accumulator_ = 0.0;
        return;
    }

    if (map_.visible() || menu_.get_show_menu()) {
        simulation_accumulator_ = 0.0;
        return;
    }

    simulation_accumulator_ += dt;
    int steps = 0;
    while (simulation_accumulator_ >= kSimulationStep
           && steps < kMaxSimulationSteps) {
        simulate(kSimulationStep);
        simulation_accumulator_ -= kSimulationStep;
        steps++;
    }
    if (steps == kMaxSimulationSteps) {
        simulation_accumulator_ = 0.0;
    }

    present(dt);
}

void game::simulate(float dt) {
    manufacturing_update(manufacturing_, dt);
    const bool market_changed =
        market_update(market_book_, station_storage_, aurels_, reputation_, dt);
    const bool contract_changed = contract_advance(contracts_, dt);
    if (market_changed || contract_changed) {
        request_save();
    }
    if (skill_update(skills_, dt * skill_bonuses_.training_speed_mult)) {
        apply_skill_bonuses();
        request_save();
    }
    const bool can_scan = !player_dead_ && !in_pod_ && !station_docked()
        && active_scene_ != nullptr && probes_.in_space > 0;
    scan_update(scan_,
                dt * skill_bonuses_.scan_speed_mult
                    * probe_scan_speed_multiplier(probes_),
                can_scan ? active_scene_->system_name() : nullptr);
    if (player_dead_) {
        death_elapsed_ += dt;
        if (active_scene_) {
            active_scene_->update(dt);
        }
        combat_feed::singleton().update(dt);
        if (!death_dialog_.visible()
            && death_elapsed_ >= kPodDeathSeconds) {
            death_dialog_.set_respawn_station(
                station_display_name(clone_.home_station).c_str());
            death_dialog_.open();
        }
        return;
    }
    if (player_ship_ && player_ship_->destroyed()) {
        if (!in_pod_) {
            handle_player_ship_destroyed();
        } else if (!player_dead_) {
            player_dead_ = true;
            death_elapsed_ = 0.0f;
            probe_lose_all(probes_);
            close_ship_menu();
            station_menu_.close();
            anchor_menu_.close();
            hangar_.close();
            market_.close();
            mission_ui_.close();
            player_info_ui_.close();
            clone_ui_.close();
            repair_ui_.close();
            scanner_.close();
            drones_ui_.close();
            ship_hold_.close();            pending_wreck_ = nullptr;
            pending_wreck_action_ = ship_action::none;
            salvage_wreck_ = nullptr;
            salvage_remaining_ = 0.0f;
            pending_container_ = nullptr;
            hack_container_ = nullptr;
            hack_remaining_ = 0.0f;
            side_bar_.cancel_input();
            clear_target();
        }
    }

    if (player_ship_ && !player_ship_->destroyed()) {
        switch (warp_.update(dt, *player_ship_,
                             window_.get_warp_renderer())) {
        case warp_driver::event::started:
            player_ship_->halt_navigation();
            active_scene_->on_warp_start();
            star_turn_from_ = active_scene_->star_direction();
            star_turn_to_ = pending_scene_ ? pending_scene_->star_direction()
                                           : star_turn_from_;
            star_turn_active_ = active_scene_->has_star()
                && pending_scene_ && pending_scene_->has_star();
            hole_turn_from_ = active_scene_->black_hole_direction();
            hole_turn_to_ = pending_scene_ ? pending_scene_->black_hole_direction()
                                           : hole_turn_from_;
            hole_turn_active_ = active_scene_->has_black_hole()
                && pending_scene_ && pending_scene_->has_black_hole();
            clear_target();
            player_ship_->clear_targets();
            player_ship_->set_warping(true);
            if (active_scene_) {
                for (ship* unit : active_scene_->ships()) {
                    if (unit) {
                        unit->clear_lock_on(player_ship_);
                    }
                }
            }
            camera_.set_target(player_ship_->position());
            anchor_menu_.close();
            close_ship_menu();
            station_menu_.close();
            ship_hold_.close();            market_.close();
            mission_ui_.close();
            player_info_ui_.close();
            clone_ui_.close();
            repair_ui_.close();
            scanner_.close();
            drones_ui_.close();
            break;
        case warp_driver::event::jump:
            handle_warp_jump();
            break;
        case warp_driver::event::finished:
            request_save();
            break;
        case warp_driver::event::none:
            break;
        }
    }

    if (warp_.spooling()) {
        active_scene_->on_warp_progress(warp_.spool_acceleration());
        if (star_turn_active_) {
            const Quaternion turn = QuaternionFromVector3ToVector3(
                star_turn_from_, star_turn_to_);
            const Vector3 direction = Vector3RotateByQuaternion(
                star_turn_from_,
                QuaternionSlerp(QuaternionIdentity(), turn,
                                warp_.travel_progress()));
            active_scene_->set_star_direction(direction);
        }
        if (hole_turn_active_) {
            const Quaternion turn = QuaternionFromVector3ToVector3(
                hole_turn_from_, hole_turn_to_);
            const Vector3 direction = Vector3RotateByQuaternion(
                hole_turn_from_,
                QuaternionSlerp(QuaternionIdentity(), turn,
                                warp_.travel_progress()));
            active_scene_->set_black_hole_direction(direction);
        }
        if (pending_scene_) {
            pending_scene_->set_preview_scale(warp_.destination_reveal());
        }
    }

    update_target_lock();
    active_scene_->update(dt);
    site_states_.tick_asteroid_respawns(active_scene_->id(), dt);
    const uint32_t respawned_anomalies = anomaly_advance(
        anomalies_, dt, anomaly_for_site(active_scene_->id()));
    for (int i = 0; i < anomaly_definition_count(); i++) {
        if (respawned_anomalies & (1u << static_cast<unsigned int>(i))) {
            site_states_.for_site(anomaly_definitions()[i].site) = site_state {};
        }
    }
    update_deployed_drones();
    update_pending_mine();
    update_wreck_actions(dt);
    update_container_actions(dt);
    if (active_scene_) {
        const int signal = scan_signal_for_site(active_scene_->id());
        if (signal >= 0 && scan_can_warp(scan_, signal)
            && active_scene_->site_complete()) {
            scan_complete_signal(scan_, signal);
            TraceLog(LOG_INFO, "scan: signal %s completed",
                     signal_definitions()[signal].id);
            request_save();
        }
        const int anomaly = anomaly_for_site(active_scene_->id());
        if (anomaly >= 0 && anomaly_can_warp(anomalies_, anomaly)
            && active_scene_->site_complete()) {
            anomaly_complete(anomalies_, anomaly);
            TraceLog(LOG_INFO, "anomaly: %s completed",
                     anomaly_definitions()[anomaly].id);
            request_save();
        }
    }
    sync_player_runtime();
}

void game::present(float dt) {
    if (player_ship_) {
        camera_.set_target(player_ship_->position());
        status_.update(dt, player_ship_->health(), player_ship_->max_health(),
                       player_ship_->capacitor(), player_ship_->capacitor_max());
    }

    const bool docked = station_docked();

    if (target_list_.get_visible() && !warp_.active() && !menu_.get_show_menu()
        && !modals_.pointer_claimed_above(target_list_)
        && !ship_menu_.visible() && !station_menu_.visible() && !photo_mode_
        && !docked) {
        if (targetable* picked = target_list_.update(
                active_scene_->ships(), active_scene_->asteroids(), target_,
                player_ship_ ? player_ship_->position() : Vector3 { 0.0f, 0.0f, 0.0f },
                player_ship_, can_target_asteroid())) {
            set_target(picked);
        }
        if (target_list_.take_close_request()) {
            game_config::singleton().set_enable_target_list(false);
            target_list_.set_visible(false);
        }
    }

    if (player_ship_ && !in_pod_ && !warp_.active()
        && !menu_.get_show_menu()
        && !modals_.pointer_claimed_above(weapon_rack_)
        && !anchor_menu_.visible() && !ship_menu_.visible()
        && !station_menu_.visible() && !photo_mode_
        && !docked) {
        weapon_rack_.update(*player_ship_, status_.bounds(),
                            target_card_bounds());
    }

    float distance_km = 0.0f;
    if (target_ && player_ship_) {
        distance_km = units_to_km(Vector3Distance(
            player_ship_->position(), target_->aim_point()));
    }
    ship* target_ship = selected_ship();
    const bool target_locks_us = target_ship && player_ship_
        && (target_ship->is_locking(player_ship_)
            || target_ship->is_locked(player_ship_));
    float salvage_progress = -1.0f;
    if (salvage_wreck_ && salvage_remaining_ > 0.0f
        && target_ == salvage_wreck_) {
        salvage_progress = Clamp(
            1.0f - salvage_remaining_ / kSalvageSeconds, 0.0f, 1.0f);
    }
    target_status_.update(
        dt, target_, distance_km,
        player_ship_ && target_ ? player_ship_->lock_progress(target_) : 0.0f,
        player_ship_ && target_ && player_ship_->is_locked(target_),
        target_locks_us,
        target_locks_us && player_ship_
            ? target_ship->lock_progress(player_ship_) : 0.0f,
        target_ship && player_ship_ && target_ship->is_locked(player_ship_),
        salvage_progress);
    target_locks_.update(player_ship_, target_, target_card_bounds());

    camera_.update(dt, route_mouse().camera_orbit);
    clamp_undock_camera();
    lighting_system::instance().set_view_position(camera_.position());
    combat_feed::singleton().update(dt);

    auto& warp = window_.get_warp_renderer();
    const Vector3 cam_forward = camera_.forward();
    warp.set_view_direction(cam_forward);
    warp.set_fov_y(camera_.fovy());

    if (player_ship_) {
        Vector3 half_extents {};
        float world_radius = 12.0f;
        if (player_ship_->hull_half_extents(half_extents)) {
            const float max_extent = fmaxf(
                half_extents.x, fmaxf(half_extents.y, half_extents.z));
            world_radius = max_extent * 1.5f;
        }

        const Vector3 cam_position = camera_.position();
        const Vector3 world_up { 0.0f, 1.0f, 0.0f };
        const Vector3 cam_right =
            Vector3Normalize(Vector3CrossProduct(cam_forward, world_up));
        const Vector3 cam_up = Vector3CrossProduct(cam_right, cam_forward);
        const Vector3 rel = Vector3Subtract(player_ship_->position(), cam_position);
        const float depth = Vector3DotProduct(rel, cam_forward);

        if (depth > 0.1f) {
            const float aspect =
                float(window_.width()) / float(window_.height());
            const float focal =
                0.5f / tanf(camera_.fovy() * 0.5f * DEG2RAD);
            const float x = Vector3DotProduct(rel, cam_right);
            const float y = Vector3DotProduct(rel, cam_up);
            const float screen_radius = world_radius * focal / depth;
            warp.set_bubble_center(Vector2 {
                0.5f + (focal / aspect) * (x / depth),
                0.5f - focal * (y / depth)
            });
            warp.set_bubble_radius(screen_radius);
            warp.set_wall_thickness(screen_radius * (0.04f / 0.37f));
        } else {
            warp.set_bubble_center(Vector2 { 2.0f, 2.0f });
            warp.set_bubble_radius(0.01f);
            warp.set_wall_thickness(0.001f);
        }

        warp.set_bubble_world(player_ship_->position(), world_radius);
    } else {
        warp.set_bubble_world(Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f);
    }
}

void game::update_target_lock() {
    if (target_ && target_->destroyed()) {
        clear_target();
        return;
    }
    if (target_ && target_->kind() == target_kind::asteroid
        && !can_target_asteroid()) {
        clear_target();
        return;
    }
    if (player_ship_ && target_
        && target_->kind() != target_kind::wreck
        && target_->kind() != target_kind::container
        && target_->kind() != target_kind::drone) {
        player_ship_->aim_at(*target_);
    }
}

void game::warp_to_signal(int index) {
    if (in_pod_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || warp_.active() || docking_active()
        || station_docked()) {
        return;
    }
    const signal_def* defs = signal_definitions();
    if (index < 0 || index >= signal_definition_count()) {
        return;
    }
    const signal_def& def = defs[index];
    if (!scan_can_warp(scan_, index)
        || !TextIsEqual(def.system, active_scene_->system_name())) {
        return;
    }
    const Vector3 start = player_ship_->position();
    const Vector3 anchor = signal_anchor_position(index);
    if (!warp_.start_alignment(*player_ship_, anchor, true, def.site)) {
        return;
    }
    player_ship_->halt_navigation();
    prepare_pending_scene(
        def.site, warp_driver::corridor_end_position(start, anchor));
    scanner_.close();
    drones_ui_.close();
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    pick_armed_ = false;
}

void game::warp_to_site(scene_id destination) {
    if (in_pod_ || player_dead_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || warp_.active() || docking_active()
        || station_docked()) {
        return;
    }
    if (destination == active_scene_->id()
        || destination == scene_id::station_interior) {
        return;
    }
    const int anomaly = anomaly_for_site(destination);
    if (anomaly >= 0 && !anomaly_can_warp(anomalies_, anomaly)) {
        return;
    }
    if (scan_signal_for_site(destination) >= 0) {
        return;
    }
    Vector3 anchor = anomaly >= 0
        ? anomaly_anchor_position(anomalies_, anomaly, active_scene_->id())
        : site_anchor_position(active_scene_->id(), destination);
    for (const warp_anchor& candidate : active_scene_->anchors()) {
        if (candidate.destination() == destination) {
            anchor = candidate.position();
            break;
        }
    }
    if (!warp_.start_alignment(*player_ship_, anchor, true, destination)) {
        return;
    }
    player_ship_->halt_navigation();
    prepare_pending_scene(
        destination,
        warp_driver::corridor_end_position(player_ship_->position(), anchor));
    scanner_.close();
    drones_ui_.close();
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    pending_container_ = nullptr;
    hack_container_ = nullptr;
    hack_remaining_ = 0.0f;
    pick_armed_ = false;
}

void game::launch_probe() {
    if (in_pod_ || player_dead_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || warp_.active() || docking_active()
        || station_docked()) {
        return;
    }
    player_ship_state* state = current_ship_state();
    if (!state) {
        return;
    }
    probe_launch(probes_, state->cargo);
}

void game::recall_probes() {
    if (in_pod_ || player_dead_ || !player_ship_ || player_ship_->destroyed()
        || !active_scene_ || warp_.active() || docking_active()
        || station_docked()) {
        return;
    }
    player_ship_state* state = current_ship_state();
    if (!state) {
        return;
    }
    probe_recall(probes_, state->cargo);
}

void game::handle_warp_jump() {
    const float orbit_distance = camera_.distance();
    const float orbit_yaw = camera_.yaw();
    const float orbit_pitch = camera_.pitch();
    const float arrival_yaw = player_ship_->yaw_deg();
    const bool carried_player = player_ship_ != nullptr;
    const ship_runtime_state carried_runtime =
        carried_player ? player_ship_->runtime_state()
                       : ship_runtime_state {};

    pending_scene_->set_preview_mode(false);
    pending_scene_->set_preview_scale(1.0f);
    if (kShowExitCorridor) {
        pending_scene_->translate(Vector3Negate(pending_corridor_offset_));
    }
    adopt_scene(std::move(pending_scene_));
    active_scene_->set_lights_active(true);
    pending_corridor_offset_ = {};

    if (player_ship_) {
        if (carried_player) {
            player_ship_->restore_runtime_state(carried_runtime);
        }
        sync_player_runtime();
        player_ship_->set_yaw_deg(arrival_yaw);

        camera_.set_target(player_ship_->position());
        camera_.set_orbit(orbit_distance, orbit_yaw, orbit_pitch);
        camera_.update(0.0f, false);
        warp_.begin_arrival(*player_ship_, window_.get_warp_renderer());
    }
    TraceLog(LOG_INFO, "warp: jump");
}

ship* game::selected_ship() const {
    if (!target_ || target_->kind() != target_kind::ship) {
        return nullptr;
    }
    return static_cast<ship*>(target_);
}

bool game::target_uses_status_card() const {
    if (!target_ || !player_ship_) {
        return false;
    }
    const int count = player_ship_->lock_count();
    for (int i = 0; i < count; i++) {
        if (player_ship_->lock_target(i) == target_) {
            return false;
        }
    }
    return true;
}

Rectangle game::target_card_bounds() const {
    return target_uses_status_card() ? target_status_.bounds() : Rectangle {};
}

void game::set_target(targetable* target) {
    if (target && target->kind() == target_kind::asteroid
        && !can_target_asteroid()) {
        return;
    }
    if (target == target_) {
        return;
    }
    target_ = target;
    if (player_ship_) {
        if (target && target->kind() == target_kind::ship) {
            player_ship_->aim_at(*target);
        } else if (target && target->kind() == target_kind::asteroid) {
            player_ship_->aim_at(*target);
        } else {
            player_ship_->clear_aim();
        }
    }
}

void game::clear_target() {
    target_ = nullptr;
    if (player_ship_) {
        player_ship_->clear_aim();
    }
}

void game::close_ship_menu() {
    ship_menu_.close();
    menu_target_ = nullptr;
}

void game::start_docking_request() {
    if (!player_ship_ || player_ship_->destroyed() || warp_.active()
        || docking_active() || !active_scene_) {
        return;
    }
    Vector3 dock_position {};
    Vector3 dock_forward {};
    if (!active_scene_->station_dock_exit(dock_position, dock_forward)) {
        return;
    }
    if (reputation_refuses_service(
            reputation_, faction_for_station(active_scene_->id()))) {
        dock_denied_timer_ = kDockDeniedSeconds;
        return;
    }
    dock_origin_scene_ = active_scene_->id();
    dock_origin_region_ = active_scene_->region_name();
    dock_origin_system_ = active_scene_->system_name();
    player_ship_->halt_navigation();
    clear_target();
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    map_.close();
    ship_hold_.close();    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    undocking_ = false;
    dock_phase_ = dock_phase::requesting;
    dock_timer_ = 0.0f;
    transition_amount_ = 0.0f;
    window_.get_transition_renderer().set_amount(0.0f);
}

void game::start_undocking() {
    if (station_docked() && !player_ship_
        && player_fleet_ships_at(fleet_, dock_origin_scene_) > 0) {
        if (!docking_active() && !warp_.active()) {
            hangar_.open(station_panel_.bounds());
        }
        return;
    }
    if (!player_ship_ || warp_.active() || docking_active()
        || !active_scene_ || !station_docked()) {
        return;
    }
    if (!in_pod_ && !ship_can_be_piloted(
            skills_, player_ship_->ship_class())) {
        const int req = ship_piloting_skill_for_size(
            player_ship_->ship_class().size);
        if (req >= 0 && req < skill_definition_count()) {
            char notice[96];
            snprintf(notice, sizeof(notice), "REQUIRES %s LV 1",
                     skill_definitions()[req].name);
            push_notice(notice);
        }
        return;
    }
    clear_target();
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    anchor_menu_.close();
    close_ship_menu();
    station_menu_.close();
    map_.close();
    station_panel_.set_visible(false);
    hangar_.close();
    market_.close();
    mission_ui_.close();
    player_info_ui_.close();
    clone_ui_.close();
    repair_ui_.close();
    scanner_.close();
    drones_ui_.close();
    ship_hold_.close();    player_ship_->halt_navigation();
    player_ship_->clear_targets();
    if (docked_ == docked_berth::exterior) {
        docked_ = docked_berth::none;
        camera_.set_orbit_limits(
            camera_min_distance_for(player_ship_), kDefaultCameraMaxDistance,
            kDefaultCameraMinPitch, kDefaultCameraMaxPitch);
        undocking_ = false;
        dock_phase_ = dock_phase::none;
        dock_timer_ = 0.0f;
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        request_save();
        return;
    }
    player_ship_->set_yaw_deg(0.0f);
    undocking_ = true;
    dock_phase_ = dock_phase::fade_out;
    dock_timer_ = 0.0f;
    transition_amount_ = 0.0f;
    window_.get_transition_renderer().set_amount(0.0f);
}

void game::begin_exterior_undock() {
    const float orbit_distance = camera_.distance();
    const float orbit_yaw = camera_.yaw();
    const float orbit_pitch = camera_.pitch();

    docked_ = docked_berth::none;
    enter_scene(make_scene(
        dock_origin_scene_, fleet_.active(), &site_states_));

    Vector3 origin {};
    Vector3 forward {};
    if (!active_scene_ || !player_ship_
        || !active_scene_->station_dock_exit(origin, forward)) {
        dock_phase_ = dock_phase::fade_in;
        dock_timer_ = 0.0f;
        return;
    }

    undock_exit_origin_ = origin;
    undock_exit_forward_ = forward;
    undock_exit_elapsed_ = 0.0f;
    const float yaw_deg = atan2f(-forward.x, -forward.z) * RAD2DEG;
    undock_exit_yaw_rad_ = yaw_deg * DEG2RAD;

    player_ship_->halt_navigation();
    player_ship_->clear_targets();
    player_ship_->set_yaw_deg(yaw_deg);
    player_ship_->set_position(origin);
    const float undock_min = fmaxf(
        kUndockExitCameraMinDistance, camera_min_distance_for(player_ship_));
    const float undock_max = fmaxf(kUndockExitCameraMaxDistance, undock_min);
    camera_.set_orbit_limits(
        undock_min, undock_max,
        kUndockExitCameraMinPitch, kUndockExitCameraMaxPitch);
    camera_.set_target(origin);
    camera_.set_orbit(
        Clamp(orbit_distance, undock_min, undock_max),
        undock_exit_yaw_rad_ + orbit_yaw,
        Clamp(orbit_pitch,
              kUndockExitCameraMinPitch, kUndockExitCameraMaxPitch));
    camera_.update(0.0f, false);

    dock_phase_ = dock_phase::undock_exit;
    dock_timer_ = 0.0f;
}

void game::advance_exterior_undock() {
    if (!player_ship_) {
        return;
    }
    const float distance = undock_exit_distance(undock_exit_elapsed_);
    player_ship_->set_position(Vector3Add(
        undock_exit_origin_,
        Vector3Scale(undock_exit_forward_, distance)));
}

void game::clamp_undock_camera() {
    if (!active_scene_ || !player_ship_) {
        return;
    }
    if (dock_phase_ == dock_phase::undock_exit) {
        const Vector3 origin = undock_exit_origin_;
        const Vector3 forward = undock_exit_forward_;
        clamp_camera_to_free(camera_, [origin, forward](const Vector3& p) {
            return dock_exit_free(p, origin, forward);
        });
    }
}

void game::advance_docking(float dt) {
    if (dock_phase_ == dock_phase::none) {
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        return;
    }

    dock_timer_ += dt;
    switch (dock_phase_) {
    case dock_phase::requesting:
        transition_amount_ = 0.0f;
        if (dock_timer_ >= kDockRequestSeconds) {
            dock_phase_ = dock_phase::accepted;
            dock_timer_ = 0.0f;
        }
        break;
    case dock_phase::accepted:
        transition_amount_ = 0.0f;
        if (dock_timer_ >= kDockAcceptedSeconds) {
            dock_phase_ = dock_phase::fade_out;
            dock_timer_ = 0.0f;
        }
        break;
    case dock_phase::fade_out: {
        transition_amount_ = smooth_transition(
            dock_timer_ / kDockFadeOutSeconds);
        if (dock_timer_ >= kDockFadeOutSeconds) {
            const bool was_undocking = undocking_;
            undocking_ = false;
            dock_timer_ = 0.0f;
            transition_amount_ = 1.0f;
            if (was_undocking) {
                begin_exterior_undock();
            } else {
                dock_phase_ = dock_phase::fade_in;
                enter_docked_scene();
            }
        }
        break;
    }
    case dock_phase::fade_in: {
        transition_amount_ = smooth_transition(
            1.0f - dock_timer_ / kDockFadeInSeconds);
        if (dock_timer_ >= kDockFadeInSeconds) {
            dock_phase_ = dock_phase::none;
            transition_amount_ = 0.0f;
        }
        break;
    }
    case dock_phase::undock_exit: {
        undock_exit_elapsed_ += dt;
        advance_exterior_undock();
        transition_amount_ = smooth_transition(
            1.0f - undock_exit_elapsed_ / kDockFadeInSeconds);
        if (undock_exit_elapsed_ >= kUndockExitSeconds) {
            dock_phase_ = dock_phase::none;
            dock_timer_ = 0.0f;
            transition_amount_ = 0.0f;
            camera_.set_orbit_limits(
                camera_min_distance_for(player_ship_), kDefaultCameraMaxDistance,
                kDefaultCameraMinPitch, kDefaultCameraMaxPitch);
            request_save();
        }
        break;
    }
    case dock_phase::none:
        break;
    }
    window_.get_transition_renderer().set_amount(transition_amount_);
}

bool game::fitting_allowed() const {
    return active_scene_ != nullptr
        && station_docked()
        && !docking_active()
        && player_ship_ != nullptr
        && !player_ship_->destroyed();
}

bool game::fit_weapon(int slot_index, const char* weapon_id) {
    if (!fitting_allowed() || !weapon_id) {
        return false;
    }
    player_ship_state& state = fleet_.active();
    if (state.class_id != player_ship_->ship_class().id) {
        return false;
    }
    const ship_class_def* cls = find_ship_class(state.class_id.c_str());
    if (!cls || slot_index < 0
        || slot_index >= static_cast<int>(cls->hardpoints.size())) {
        return false;
    }
    const weapon_def* weapon = find_weapon(weapon_id);
    if (!weapon
        || !weapon_fits(cls->hardpoints[slot_index].size, weapon->size)) {
        return false;
    }
    const std::string old_id = slot_index < static_cast<int>(state.weapons.size())
        ? state.weapons[slot_index]
        : std::string();
    if (old_id == weapon_id) {
        return true;
    }
    if (station_storage_.cargo_count(dock_origin_scene_, weapon_id) <= 0) {
        return false;
    }
    if (!player_fleet_fit_weapon(state, slot_index, weapon_id)
        || !player_ship_->install_weapon(slot_index, *weapon)) {
        return false;
    }
    station_storage_.remove_cargo(dock_origin_scene_, weapon_id, 1);
    if (!old_id.empty()) {
        station_storage_.add_cargo(
            dock_origin_scene_, old_id.c_str(), 1);
    }
    return true;
}

bool game::clear_slot(int slot_index) {
    if (!fitting_allowed()) {
        return false;
    }
    player_ship_state& state = fleet_.active();
    if (state.class_id != player_ship_->ship_class().id) {
        return false;
    }
    const std::string old_id = slot_index < static_cast<int>(state.weapons.size())
        ? state.weapons[slot_index]
        : std::string();
    if (!player_fleet_clear_weapon(state, slot_index)) {
        return false;
    }
    player_ship_->remove_weapon(slot_index);
    if (!old_id.empty()
        && !station_storage_.add_cargo(
            dock_origin_scene_, old_id.c_str(), 1)) {
        player_fleet_fit_weapon(state, slot_index, old_id.c_str());
        const weapon_def* weapon = find_weapon(old_id.c_str());
        if (weapon) {
            player_ship_->install_weapon(slot_index, *weapon);
        }
        return false;
    }
    return true;
}

void game::enter_docked_scene() {
    pending_scene_.reset();
    pending_corridor_offset_ = {};
    in_pod_ = false;
    player_dead_ = false;
    death_elapsed_ = 0.0f;
    if (fleet_.has_active()) {
        fleet_.active().station = dock_origin_scene_;
    } else if (player_fleet_ships_at(fleet_, dock_origin_scene_) == 0) {
        grant_starter_corvette(dock_origin_scene_);
    }
    if (!fleet_.has_active()) {
        docked_ = docked_berth::interior;
        enter_scene(make_empty_station_interior_scene(
            dock_origin_region_, dock_origin_system_));
        hangar_.open(station_panel_.bounds());
        request_save();
        return;
    }
    const ship_class_def* cls =
        find_ship_class(fleet_.active().class_id.c_str());
    if (ship_uses_exterior_berth(cls)) {
        docked_ = docked_berth::exterior;
        enter_scene(make_scene(
        dock_origin_scene_, fleet_.active(), &site_states_));
        Vector3 berth {};
        Vector3 forward {};
        if (active_scene_ && active_scene_->station_capital_berth(berth, forward)) {
            const float yaw_deg = atan2f(-forward.x, -forward.z) * RAD2DEG;
            if (player_ship_) {
                player_ship_->halt_navigation();
                player_ship_->clear_targets();
                player_ship_->set_yaw_deg(yaw_deg);
                player_ship_->set_position(berth);
            }
            const float min_distance = camera_min_distance_for(player_ship_);
            camera_.set_orbit_limits(
                min_distance, kDefaultCameraMaxDistance,
                kDefaultCameraMinPitch, kDefaultCameraMaxPitch);
            camera_.set_target(berth);
            camera_.set_orbit(
                fmaxf(min_distance * 2.4f, 160.0f),
                yaw_deg * DEG2RAD + 0.65f, 0.32f);
            camera_.update(0.0f, false);
        } else if (player_ship_) {
            camera_.set_target(player_ship_->position());
        }
    } else {
        docked_ = docked_berth::interior;
        enter_scene(make_station_interior_scene(
            fleet_.active(), dock_origin_region_, dock_origin_system_));
    }
    request_save();
}

void game::switch_active_ship(int index) {
    if (index < 0 || index >= fleet_.size()
        || fleet_.at(index).station != dock_origin_scene_) {
        return;
    }
    const ship_class_def* target_class =
        find_ship_class(fleet_.at(index).class_id.c_str());
    if (target_class && !ship_can_be_piloted(skills_, *target_class)) {
        const int req = ship_piloting_skill_for_size(target_class->size);
        if (req >= 0 && req < skill_definition_count()) {
            char notice[96];
            snprintf(notice, sizeof(notice), "REQUIRES %s LV 1",
                     skill_definitions()[req].name);
            push_notice(notice);
        }
        return;
    }
    sync_player_runtime();
    if (!fleet_.set_active(index)) {
        return;
    }
    const ship_class_def* cls =
        find_ship_class(fleet_.active().class_id.c_str());
    if (cls) {
        station_panel_.set_ship_name(cls->name);
    }
    const bool new_exterior = ship_uses_exterior_berth(cls);
    const bool old_exterior = docked_ == docked_berth::exterior;
    if (station_docked() && new_exterior != old_exterior) {
        undocking_ = false;
        dock_phase_ = dock_phase::fade_out;
        dock_timer_ = 0.0f;
        transition_amount_ = 0.0f;
        window_.get_transition_renderer().set_amount(0.0f);
        return;
    }
    enter_docked_scene();
}

ship* game::raycast_ship(const Ray& ray,
                         const std::vector<ship*>& candidates) const {
    const Vector3 end = Vector3Add(
        ray.position, Vector3Scale(ray.direction, 20000.0f));

    ship* best = nullptr;
    float best_distance = 0.0f;
    for (ship* candidate : candidates) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        if (!candidate->blocks_line(ray.position, end)) {
            continue;
        }
        const float distance = Vector3Distance(ray.position, candidate->position());
        if (!best || distance < best_distance) {
            best = candidate;
            best_distance = distance;
        }
    }
    return best;
}

relic_container* game::raycast_container(
    const Ray& ray, const std::vector<relic_container*>& candidates) const {
    const Vector3 end = Vector3Add(
        ray.position, Vector3Scale(ray.direction, 20000.0f));
    relic_container* best = nullptr;
    float best_distance = 0.0f;
    for (relic_container* candidate : candidates) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        if (!candidate->blocks_line(ray.position, end)) {
            continue;
        }
        const float distance =
            Vector3Distance(ray.position, candidate->aim_point());
        if (!best || distance < best_distance) {
            best = candidate;
            best_distance = distance;
        }
    }
    return best;
}

wreck* game::raycast_wreck(
    const Ray& ray, const std::vector<wreck*>& candidates) const {
    const Vector3 end = Vector3Add(
        ray.position, Vector3Scale(ray.direction, 20000.0f));
    wreck* best = nullptr;
    float best_distance = 0.0f;
    for (wreck* candidate : candidates) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        if (!candidate->blocks_line(ray.position, end)) {
            continue;
        }
        const float distance =
            Vector3Distance(ray.position, candidate->aim_point());
        if (!best || distance < best_distance) {
            best = candidate;
            best_distance = distance;
        }
    }
    return best;
}

asteroid_rock* game::raycast_asteroid(
    const Ray& ray, const std::vector<asteroid_rock*>& candidates) const {
    const Vector3 end = Vector3Add(
        ray.position, Vector3Scale(ray.direction, 20000.0f));

    asteroid_rock* best = nullptr;
    float best_distance = 0.0f;
    for (asteroid_rock* candidate : candidates) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        if (!candidate->blocks_line(ray.position, end)) {
            continue;
        }
        const float distance =
            Vector3Distance(ray.position, candidate->position);
        if (!best || distance < best_distance) {
            best = candidate;
            best_distance = distance;
        }
    }
    return best;
}

void game::issue_double_click_order() {
    if (!player_ship_ || !active_scene_ || player_ship_->destroyed()) {
        return;
    }

    const Ray ray = GetScreenToWorldRayEx(
        GetMousePosition(), camera_.get_camera(), window_.width(), window_.height());

    if (ship* hit = raycast_ship(ray, active_scene_->ships())) {
        if (hit->relation() == ship_relation::hostile) {
            set_target(hit);
        }
        player_ship_->order_approach(*hit);
        return;
    }

    if (wreck* hit = raycast_wreck(ray, active_scene_->wrecks())) {
        set_target(hit);
        player_ship_->order_approach(*hit);
        return;
    }

    if (relic_container* hit =
            raycast_container(ray, active_scene_->containers())) {
        set_target(hit);
        player_ship_->order_approach(*hit);
        return;
    }

    if (asteroid_rock* hit = raycast_asteroid(ray, active_scene_->asteroids())) {
        set_target(hit);
        player_ship_->order_approach(*hit);
        return;
    }

    if (fabsf(ray.direction.y) < 1e-4f) {
        return;
    }
    const float t = (player_ship_->position().y - ray.position.y)
        / ray.direction.y;
    if (t <= 0.0f) {
        return;
    }

    player_ship_->order_fly_to(
        Vector3Add(ray.position, Vector3Scale(ray.direction, t)));
}

void game::select_target_at_mouse() {
    const Vector2 mouse = GetMousePosition();
    const Ray ray = GetScreenToWorldRayEx(
        mouse, camera_.get_camera(), window_.width(), window_.height());

    if (ship* best = raycast_ship(ray, hostiles_)) {
        set_target(best);
        return;
    }

    if (active_scene_) {
        if (wreck* hit = raycast_wreck(ray, active_scene_->wrecks())) {
            set_target(hit);
            return;
        }
        if (relic_container* hit =
                raycast_container(ray, active_scene_->containers())) {
            set_target(hit);
            return;
        }
    }

    if (can_target_asteroid() && active_scene_) {
        if (asteroid_rock* hit =
                raycast_asteroid(ray, active_scene_->asteroids())) {
            set_target(hit);
            return;
        }
    }

    ship* best = brackets_.pick(camera_, window_.width(), window_.height(),
                                hostiles_, selected_ship(), mouse);
    if (best) {
        set_target(best);
        return;
    }

    if (active_scene_) {
        if (wreck* hit = brackets_.pick_wreck(
                camera_, window_.width(), window_.height(),
                active_scene_->wrecks(), target_, mouse)) {
            set_target(hit);
            return;
        }
        if (relic_container* hit = brackets_.pick_container(
                camera_, window_.width(), window_.height(),
                active_scene_->containers(), target_, mouse)) {
            set_target(hit);
            return;
        }
    }

    if (can_target_asteroid() && active_scene_) {
        if (asteroid_rock* hit = brackets_.pick_asteroid(
                camera_, window_.width(), window_.height(),
                active_scene_->asteroids(), target_, mouse)) {
            set_target(hit);
            return;
        }
    }

    if (target_) {
        if (marker_.contains(
                camera_, window_.width(), window_.height(), *target_,
                player_ship_ ? player_ship_->lock_progress(target_) : 0.0f,
                mouse)) {
            return;
        }
    }

    set_target(nullptr);
}

void game::render() {
    using clock = std::chrono::high_resolution_clock;

    bool show_hud = game_config::singleton().get_enable_debug_hud();
    window_.set_pass_timings_enabled(show_hud);

    if (window_.width() != settings_layout_width_
        || window_.height() != settings_layout_height_) {
        build_settings_menu();
    }

    if (map_.visible()) {
        map_.draw(window_.width(), window_.height());
        cursor_.draw();
        return;
    }

    if (!started_) {
        window_.begin_scene_pass();
        window_.begin_mode_3d(camera_.get_camera());
        sky_.draw(camera_.get_camera(),
                  window_.get_warp_renderer().get_relativity_velocity());
        window_.end_mode_3d();
        window_.end_scene_pass();

        auto& bloom_pass = window_.get_bloom_renderer();
        if (bloom_pass.is_enabled()) {
            bloom_pass.begin_flare_pass();
            bloom_pass.end_flare_pass();
            bloom_pass.set_streak_origin(Vector2 { -1.0f, -1.0f });
        }

        window_.apply();
        if (save_slots_.visible()) {
            save_slots_.draw();
        } else {
            start_screen_.draw(menu_.get_show_menu());
            menu_.draw(true, start_screen_.content_top(),
                       window_.height() - 30);
        }
        cursor_.draw();
        return;
    }

    const bool warp_active = warp_.active();

    clock::time_point scene_t0;
    if (show_hud) scene_t0 = clock::now();

    const Vector3 sky_velocity =
        window_.get_warp_renderer().get_relativity_velocity();
    active_scene_->set_sky_velocity(sky_velocity);
    if (kShowExitCorridor && pending_scene_) {
        pending_scene_->set_sky_velocity(sky_velocity);
    }

    black_hole* hole = active_scene_
        ? active_scene_->black_hole_object() : nullptr;
    bool hole_prepass = false;
    if (hole) {
        if (!warp_active && hole->visible()) {
            const black_hole_render_quality quality =
                black_hole_quality_for_config();
            const int rt_w = std::max(
                1, static_cast<int>(std::lround(
                       window_.width() * quality.rt_scale)));
            const int rt_h = std::max(
                1, static_cast<int>(std::lround(
                       window_.height() * quality.rt_scale)));
            hole->render_prepass(camera_, rt_w, rt_h, window_.clip_near(),
                                 window_.clip_far(), quality.max_steps,
                                 quality.sub_steps, quality.slab_samples);
            hole_prepass = hole->prepass_active();
        }
        if (!hole_prepass) {
            hole->disable_prepass();
        }
    }
    if (pending_scene_ && pending_scene_->black_hole_object()) {
        pending_scene_->black_hole_object()->disable_prepass();
    }

    window_.begin_scene_pass();
    window_.begin_mode_3d(camera_.get_camera());
    sky_.draw(camera_.get_camera(), sky_velocity);
    if (hole_prepass) {
        hole->draw_prepass_overlay();
    }
    active_scene_->draw(camera_, window_.height());
    if (kShowExitCorridor && pending_scene_) {
        pending_scene_->draw(camera_, window_.height());
    }

    if (player_ship_) {
        const Vector3 forward = Vector3Transform(
            Vector3 { 0.0f, 0.0f, -1.0f },
            MatrixRotateY(player_ship_->yaw_deg() * DEG2RAD));
        tunnel_.draw(player_ship_->position(), forward,
                     warp_.tunnel_amount(), warp_.tunnel_time());
    }

    if (!warp_active && !photo_mode_
        && game_config::singleton().get_enable_grid_draw()
        && player_ship_
        && !station_docked()) {
        grid_.draw(player_ship_->position());
    }

    window_.end_mode_3d();
    window_.end_scene_pass();

    auto& bloom_pass = window_.get_bloom_renderer();
    if (bloom_pass.is_enabled()) {
        bloom_pass.begin_flare_pass();
        Vector2 flare_origin = active_scene_->draw_flares(
            camera_, bloom_pass.flare_width(), bloom_pass.flare_height(), window_.height());
        bloom_pass.end_flare_pass();
        bloom_pass.set_streak_origin(flare_origin);
    }


    double scene_ms = 0.0;
    if (show_hud) {
        scene_ms = std::chrono::duration<double, std::milli>(
            clock::now() - scene_t0).count();
    }

    window_.apply();

    if (photo_mode_) {
        return;
    }

    const bool docked = station_docked();

    if (docked) {
        const grid_def& station_def = grid_def_for(dock_origin_scene_);
        location_tag_.draw(station_def.region, station_def.system,
                           station_def.site);
    } else {
        location_tag_.draw(active_scene_->region_name(),
                           active_scene_->system_name(),
                           active_scene_->site_name());
    }

    if (game_config::singleton().get_show_fps()) {
        const float s = ui_metrics_current().hud_scale;
        const int font_size = ui_scaled(12, s, 9);
        char fps_text[32];
        snprintf(fps_text, sizeof(fps_text), "%d FPS", GetFPS());
        const int margin = ui_scaled(14, s, 8);
        const int x = window_.width() - margin
            - MeasureText(fps_text, font_size);
        const int y = ui_scaled(12, s, 6);
        DrawText(fps_text, x + 1, y + 1, font_size, Fade(BLACK, 0.7f));
        DrawText(fps_text, x, y, font_size,
                 Color { 200, 212, 226, 190 });
    }

    if (!warp_active) {
        if (docked) {
            const faction_id station_faction =
                faction_for_station(dock_origin_scene_);
            station_panel_.draw(
                active_scene_->region_name(), active_scene_->system_name(),
                aurels_, faction_name(station_faction),
                reputation_standing(reputation_, station_faction));
        } else {
            broadcast_.draw(window_.width(), window_.height(),
                            combat_feed::singleton());
            brackets_.draw(camera_, window_.width(), window_.height(),
                           active_scene_->ships(), active_scene_->asteroids(),
                           active_scene_->wrecks(),
                           active_scene_->containers(), target_, player_ship_);
            brackets_.draw_owned(camera_, window_.width(), window_.height(),
                                 player_ship_, active_scene_->drones());

            if (player_ship_) {
                for (const warp_anchor& anchor : active_scene_->anchors()) {
                    anchor.draw(camera_, window_.width(), window_.height(),
                                player_ship_->position());
                }
                for (const auto& anchor : signal_anchors_) {
                    if (anchor) {
                        anchor->draw(camera_, window_.width(),
                                     window_.height(),
                                     player_ship_->position());
                    }
                }
            }

            status_.draw();
            if (player_ship_ && !in_pod_) {
                weapon_rack_.draw(*player_ship_, status_.bounds(),
                                  target_card_bounds());
            }
            target_locks_.draw();
            if (target_ && player_ship_) {
                const float distance_km = units_to_km(Vector3Distance(
                    player_ship_->position(), target_->aim_point()));
                marker_.draw(camera_, window_.width(), window_.height(),
                             *target_, distance_km,
                             player_ship_->lock_progress(target_),
                             player_ship_->is_locked(target_));
                if (target_uses_status_card()) {
                    target_status_.draw();
                }
            }

            struct bottom_status_line {
                const char* text;
                float alpha;
            };
            std::vector<bottom_status_line> status_lines;
            if (salvage_wreck_ && salvage_remaining_ > 0.0f) {
                status_lines.push_back({ "SALVAGING WRECK", 1.0f });
            }
            if (hack_container_ && hack_remaining_ > 0.0f) {
                status_lines.push_back({ "HACKING CONTAINER", 1.0f });
            }
            if (dock_phase_ == dock_phase::requesting) {
                const float alpha = Clamp(dock_timer_ / 0.12f, 0.0f, 1.0f)
                    * Clamp((kDockRequestSeconds - dock_timer_) / 0.10f, 0.0f, 1.0f);
                status_lines.push_back({ "DOCKING REQUEST SENT", alpha });
            } else if (dock_phase_ == dock_phase::accepted) {
                const float alpha = Clamp(dock_timer_ / 0.12f, 0.0f, 1.0f)
                    * Clamp((kDockAcceptedSeconds - dock_timer_) / 0.15f, 0.0f, 1.0f);
                status_lines.push_back({ "DOCKING REQUEST ACCEPTED", alpha });
            }
            if (dock_denied_timer_ > 0.0f) {
                const float elapsed = kDockDeniedSeconds - dock_denied_timer_;
                const float alpha = Clamp(elapsed / 0.12f, 0.0f, 1.0f)
                    * Clamp(dock_denied_timer_ / 0.15f, 0.0f, 1.0f);
                status_lines.push_back({
                    "DOCKING REQUEST DENIED - STANDING TOO LOW", alpha
                });
            }
            if (loot_notice_timer_ > 0.0f) {
                const float elapsed = kLootNoticeSeconds - loot_notice_timer_;
                const float alpha = Clamp(elapsed / 0.12f, 0.0f, 1.0f)
                    * Clamp(loot_notice_timer_ / 0.15f, 0.0f, 1.0f);
                status_lines.push_back({ "LOOT COMPLETE", alpha });
            }
            for (size_t i = 0; i < status_lines.size(); i++) {
                dock_status_.draw(window_.width(), window_.height(),
                                  status_lines[i].text, status_lines[i].alpha,
                                  int(i));
            }
        }
    } else if (warp_.spooling()) {
        const float elapsed = warp_.tunnel_time();
        const float progress = Clamp(
            elapsed / warp_timing::kSpoolSeconds, 0.0f, 1.0f);
        const float fade_in = Clamp(elapsed / 0.35f, 0.0f, 1.0f);
        const float fade_out = 1.0f - Clamp(
            (progress - 0.92f) / 0.08f, 0.0f, 1.0f);
        warp_status_.draw(window_.width(), window_.height(), progress,
                         fade_in * fade_out);
    }

    side_bar_.draw(game_config::singleton().get_enable_grid_draw(),
                   !docked,
                   game_config::singleton().get_enable_target_list(),
                   !docked, ship_hold_.visible(),
                   !in_pod_ && fleet_.has_active(), menu_.get_show_menu(),
                   scanner_.visible(), !docked, drones_ui_.visible(),
                   !docked && !in_pod_, player_info_ui_.visible());

    if (!menu_.get_show_menu()) {
        for (const modal_layer* layer : modals_.layers()) {
            if (layer == &target_list_) {
                if (!docked && !warp_active && target_list_.get_visible()) {
                    target_list_.draw(target_);
                }
            } else if (layer == &hangar_) {
                if (docked && !warp_active && hangar_.visible()) {
                    hangar_.draw(fleet_, station_storage_, skills_,
                                 dock_origin_scene_, station_panel_.bounds());
                }
            } else if (layer == &market_) {
                if (docked && !warp_active && market_.visible()) {
                    market_.draw(station_storage_, manufacturing_,
                                 market_book_, contracts_, reputation_,
                                 dock_origin_scene_, aurels_,
                                 station_panel_.bounds());
                }
            } else if (layer == &mission_ui_) {
                if (docked && !warp_active && mission_ui_.visible()) {
                    mission_ui_.draw(missions_, station_storage_,
                                     reputation_);
                }
            } else if (layer == &scanner_) {
                if (!docked && !warp_active && scanner_.visible()
                    && active_scene_) {
                    scanner_probe_info probe_info;
                    probe_info.in_space = probes_.in_space;
                    if (player_ship_state* state = current_ship_state()) {
                        probe_info.in_cargo =
                            player_fleet_cargo_count(*state, "probe_core");
                    }
                    scanner_.draw(scan_, anomalies_, probe_info,
                                  active_scene_->system_name());
                }
            } else if (layer == &player_info_ui_) {
                if (!warp_active && player_info_ui_.visible()) {
                    player_info_ui_.draw(skills_, clone_, player_info_ctx());
                }
            } else if (layer == &clone_ui_) {
                if (docked && !warp_active && clone_ui_.visible()) {
                    clone_ui_.draw(clone_, station_storage_,
                                   dock_origin_scene_, aurels_);
                }
            } else if (layer == &repair_ui_) {
                if (docked && !warp_active && repair_ui_.visible()) {
                    repair_ui_.draw(make_repair_context());
                }
            } else if (layer == &drones_ui_) {
                if (!docked && !warp_active && drones_ui_.visible()) {
                    drones_ui_.draw(make_drone_context());
                }
            } else if (layer == &ship_hold_) {
                if (ship_hold_.visible() && !in_pod_ && fleet_.has_active()) {
                    const bool station_open = station_docked();
                    const std::vector<cargo_entry>* station_items =
                        station_open
                        ? &station_storage_.cargo(dock_origin_scene_)
                        : nullptr;
                    ship_hold_.draw(fleet_.active().cargo, station_items);
                }
            } else if (layer == &dev_panel_) {
                if (dev_panel_.visible()) {
                    dev_panel_.draw(build_dev_context());
                }
            }
        }
    }

    menu_.draw(route_mouse().menu_input);

    draw_notices();
    draw_save_feedback();

    if (show_hud) {
        Vector3 vel = window_.get_warp_renderer().get_velocity();
        float beta = Vector3Length(vel);

        auto timings = window_.pass_timings();
        timings["scene"] = scene_ms;
        if (!modals_.pointer_claimed_above(debug_window_)) {
            debug_window_.update(beta, camera_.forward(), timings);
        }
        debug_window_.draw();
        if (active_scene_ && target_
            && target_->kind() == target_kind::ship) {
            const std::string ai_text = active_scene_->ai_debug_text(
                static_cast<const ship*>(target_));
            if (!ai_text.empty()) {
                DrawText(ai_text.c_str(), 18, 18, 14,
                         Color { 120, 255, 180, 220 });
            }
        }
    }

    anchor_menu_.draw();
    ship_menu_.draw();
    station_menu_.draw();
    cursor_.draw();

    if (transition_amount_ > 0.001f) {
        DrawRectangle(0, 0, window_.width(), window_.height(),
                      Fade(BLACK, transition_amount_));
    }

    const bool undocking_state =
        (undocking_ && dock_phase_ == dock_phase::fade_out)
        || dock_phase_ == dock_phase::undock_exit;
    if (!warp_active && undocking_state) {
        float alpha = 1.0f;
        if (dock_phase_ == dock_phase::undock_exit) {
            alpha = Clamp(
                (kUndockExitSeconds - undock_exit_elapsed_) / 0.4f,
                0.0f, 1.0f);
        }
        dock_status_.draw(window_.width(), window_.height(),
                          "UNDOCKING", alpha);
    }

    if (player_dead_) {
        const float fade = death_dialog_.visible()
            ? 1.0f
            : Clamp(death_elapsed_ / kPodDeathSeconds, 0.0f, 1.0f);
        DrawRectangle(0, 0, window_.width(), window_.height(),
                      Fade(BLACK, fade));
    }
    death_dialog_.draw(window_.width(), window_.height());
    if (death_dialog_.visible()) {
        cursor_.draw();
    }
}

// ============================================================================
// Main loop
// ============================================================================

void game::run() {
    while (!game_config::singleton().get_should_exit() && !WindowShouldClose()) {
        window_.begin_drawing();

        const float dt = fminf(GetFrameTime(), kMaxFrameTime);
        handle_input();
        update(dt);
        render();

        window_.end_drawing();
    }
}
