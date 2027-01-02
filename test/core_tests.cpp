#include <raylib.h>
#include <raymath.h>

#include <cmath>
#include <filesystem>

#include "test_check.hpp"

#include "ai/ship_ai.hpp"
#include "camera.hpp"
#include "clone/clone.hpp"
#include "combat/loot.hpp"
#include "combat/weapon_def.hpp"
#include "drone/drone.hpp"
#include "economy/contracts.hpp"
#include "economy/economy.hpp"
#include "economy/market.hpp"
#include "exploration/anomaly.hpp"
#include "exploration/probe.hpp"
#include "reputation/reputation.hpp"
#include "exploration/scan.hpp"
#include "missions/mission.hpp"
#include "save/save.hpp"
#include "scenes/grid_def.hpp"
#include "scenes/site_state.hpp"
#include "scenes/system_layout.hpp"
#include "skills/skill.hpp"
#include "scenes/scene_rebase.hpp"
#include "scenes/scene_id.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_repair.hpp"
#include "ship/station_storage.hpp"
#include "utils/game_config.hpp"
#include "utils/screen_projection.hpp"

namespace {

void test_game_config() {
    game_config& config = game_config::singleton();
    const std::string config_file = save_file_path("settings.ini");
    save_remove_file(config_file);
    const bool old_exit = config.get_should_exit();
    const bool old_grid = config.get_enable_grid_draw();
    const bool old_debug = config.get_enable_debug_hud();
    const bool old_show_fps = config.get_show_fps();
    const bool old_targets = config.get_enable_target_list();
    const bool old_bloom = config.get_enable_bloom();
    const bool old_fxaa = config.get_enable_fxaa();
    const int old_fps = config.get_max_fps();
    const int old_quality = config.get_black_hole_quality();
    const int old_inertia = config.get_camera_inertia();
    const int old_ssaa = config.get_ssaa_scale();

    check(!config.get_should_exit(), "default config does not exit");
    check(!config.get_enable_grid_draw(), "default config hides the grid");
    check(!config.get_enable_debug_hud(), "default config hides debug hud");
    check(!config.get_show_fps(), "default config hides the fps counter");
    check(!config.get_enable_target_list(), "default config hides target list");
    check(config.get_enable_bloom(), "default config enables bloom");
    check(config.get_enable_fxaa(), "default config enables fxaa");
    check(config.get_max_fps() == 80, "default config targets 80 fps");
    check(config.get_black_hole_quality() == 4,
          "default black hole quality is the high setting");
    check(config.get_camera_inertia() == 10, "default camera inertia is 10");
    check(config.get_ssaa_scale() == 125, "default SSAA scale is 1.25x");

    config.set_should_exit(true);
    check(config.get_should_exit(), "should_exit setter stores its flag");
    config.set_enable_grid_draw(true);
    check(config.get_enable_grid_draw(), "grid setter stores its flag");
    config.set_enable_debug_hud(true);
    check(config.get_enable_debug_hud(), "debug hud setter stores its flag");
    config.set_show_fps(true);
    check(config.get_show_fps(), "fps counter setter stores its flag");
    config.set_enable_target_list(true);
    check(config.get_enable_target_list(), "target list setter stores its flag");
    config.set_enable_bloom(false);
    check(!config.get_enable_bloom(), "bloom setter clears its flag");
    config.set_enable_fxaa(false);
    check(!config.get_enable_fxaa(), "fxaa setter clears its flag");

    config.set_max_fps(120);
    check(config.get_max_fps() == 120, "max fps setter stores its value");

    config.set_black_hole_quality(1);
    check(config.get_black_hole_quality() == 2,
          "black hole quality clamps up to the minimum");
    config.set_black_hole_quality(9);
    check(config.get_black_hole_quality() == 4,
          "black hole quality clamps down to the maximum");
    config.set_black_hole_quality(3);
    check(config.get_black_hole_quality() == 3,
          "black hole quality accepts values inside the range");

    config.set_camera_inertia(-5);
    check(config.get_camera_inertia() == 0,
          "camera inertia clamps up to zero");
    config.set_camera_inertia(50);
    check(config.get_camera_inertia() == 20,
          "camera inertia clamps down to the maximum");
    config.set_camera_inertia(4);
    check(config.get_camera_inertia() == 4,
          "camera inertia accepts values inside the range");

    config.set_ssaa_scale(50);
    check(config.get_ssaa_scale() == 100, "SSAA scale clamps up to 1x");
    config.set_ssaa_scale(400);
    check(config.get_ssaa_scale() == 200, "SSAA scale clamps down to 2x");
    config.set_ssaa_scale(175);
    check(config.get_ssaa_scale() == 175,
          "SSAA scale accepts values inside the range");

    config.set_should_exit(old_exit);
    config.set_enable_grid_draw(old_grid);
    config.set_enable_debug_hud(old_debug);
    config.set_show_fps(old_show_fps);
    config.set_enable_target_list(old_targets);
    config.set_enable_bloom(old_bloom);
    config.set_enable_fxaa(old_fxaa);
    config.set_max_fps(old_fps);
    config.set_black_hole_quality(old_quality);
    config.set_camera_inertia(old_inertia);
    config.set_ssaa_scale(old_ssaa);
    save_remove_file(config_file);
}

void test_config_persistence() {
    game_config& config = game_config::singleton();
    const std::string config_file = save_file_path("settings.ini");
    save_remove_file(config_file);
    config.reset_to_defaults();
    check(!config.get_enable_grid_draw() && config.get_max_fps() == 80
              && config.get_ssaa_scale() == 125
              && config.get_resolution_width() == 1600
              && config.get_resolution_height() == 800
              && config.get_last_save_slot() == -1,
          "reset_to_defaults restores every persisted setting");

    config.set_enable_grid_draw(true);
    config.set_show_fps(true);
    config.set_enable_target_list(true);
    config.set_enable_bloom(false);
    config.set_enable_fxaa(false);
    config.set_max_fps(144);
    config.set_black_hole_quality(3);
    config.set_camera_inertia(4);
    config.set_ssaa_scale(175);
    config.set_resolution(1280, 720);
    config.set_last_save_slot(2);
    config.reset_to_defaults();
    check(!config.get_enable_grid_draw() && config.get_max_fps() == 80,
          "reset_to_defaults clears changed settings before loading");
    config.load();
    check(config.get_enable_grid_draw() && config.get_show_fps()
              && config.get_enable_target_list()
              && !config.get_enable_bloom() && !config.get_enable_fxaa()
              && config.get_max_fps() == 144
              && config.get_black_hole_quality() == 3
              && config.get_camera_inertia() == 4
              && config.get_ssaa_scale() == 175
              && config.get_resolution_width() == 1280
              && config.get_resolution_height() == 720
              && config.get_last_save_slot() == 2,
          "settings and continue slot round-trip through settings.ini");

    check(save_write_file(config_file, { 'b', 'a', 'd' }),
          "invalid settings fixture writes");
    config.load();
    check(config.get_enable_bloom() && config.get_max_fps() == 80
              && config.get_resolution_width() == 1600
              && config.get_last_save_slot() == -1,
          "invalid settings file falls back to defaults");
    config.reset_to_defaults();
    save_remove_file(config_file);
}

void test_scene_rebase() {
    const Vector3 source { -10.0f, 5.0f, 2.0f };
    const Vector3 destination { 40.0f, -3.0f, 12.0f };
    const scene_rebase rebase = scene_rebase::between(source, destination);

    check(Vector3Distance(rebase.translation,
                          Vector3Subtract(destination, source)) < 1e-5f,
          "scene rebase stores the destination minus source offset");
    check(Vector3Distance(rebase.apply(source), destination) < 1e-4f,
          "scene rebase maps the source player to the destination player");

    const Vector3 point { 3.0f, 4.0f, 5.0f };
    check(Vector3Distance(rebase.apply(point), Vector3Add(point, rebase.translation))
              < 1e-4f,
          "scene rebase translates any point by the same offset");

    const scene_rebase identity = scene_rebase::between(source, source);
    check(Vector3Length(identity.translation) < 1e-5f,
          "scene rebase between the same point is the identity");
    check(Vector3Distance(identity.apply(point), point) < 1e-4f,
          "identity rebase leaves points unchanged");

    const scene_rebase reverse = scene_rebase::between(destination, source);
    check(Vector3Distance(reverse.apply(rebase.apply(point)), point) < 1e-4f,
          "scene rebase is invertible by reversing its endpoints");
}

void test_screen_projection() {
    const int width = 320;
    const int height = 180;
    const camera_3d camera(
        Vector3 { 0.0f, 0.0f, 10.0f },
        Vector3 { 0.0f, 0.0f, 0.0f },
        Vector3 { 0.0f, 1.0f, 0.0f },
        45.0f);

    Vector2 screen { -1.0f, -1.0f };
    check(screen_projection::project(
              camera, width, height, Vector3 { 0.0f, 0.0f, 0.0f }, &screen),
          "point in front of the camera projects");
    check_near(screen.x, float(width) * 0.5f, 1.0f,
               "screen center projects to the viewport center x");
    check_near(screen.y, float(height) * 0.5f, 1.0f,
               "screen center projects to the viewport center y");

    Vector2 sentinel { -99.0f, -99.0f };
    check(!screen_projection::project(
              camera, width, height, Vector3 { 0.0f, 0.0f, 20.0f }, &sentinel),
          "point behind the camera is rejected");
    check(sentinel.x == -99.0f && sentinel.y == -99.0f,
          "rejected projection leaves the output untouched");

    const Vector3 near_plane_point { 0.0f, 0.0f, 1.0f };
    check(!screen_projection::project(
              camera, width, height, near_plane_point, &screen, 0.0f, 10.0f),
          "min_forward_dot rejects a point too close to the camera plane");
    check(screen_projection::project(
              camera, width, height, near_plane_point, &screen, 0.0f, 8.0f),
          "min_forward_dot accepts a point beyond the threshold");

    const Vector3 side_point { 40.0f, 0.0f, 0.0f };
    const Vector2 raw = GetWorldToScreenEx(
        side_point, camera.get_camera(), width, height);
    check(raw.x > float(width),
          "side point lands outside the viewport in raw projection");
    check(!screen_projection::project(
              camera, width, height, side_point, &screen),
          "point outside the viewport is rejected without a margin");
    const float margin = raw.x - float(width) + 4.0f;
    check(screen_projection::project(
              camera, width, height, side_point, &screen, margin),
          "margin includes a point just outside the viewport");
}

void test_camera_zoom() {
    game_config& config = game_config::singleton();
    const int old_inertia = config.get_camera_inertia();
    config.set_camera_inertia(10);
    {
        camera_3d camera;
        camera.set_orbit(100.0f, 0.0f, 0.0f);
        camera.zoom_notches(1.0f);
        camera.update(0.016f, true);
        const float first = camera.distance();
        check(first < 100.0f && first > 100.0f / 1.15f,
              "zoom glides instead of jumping on a wheel notch");
        for (int i = 0; i < 120; i++) {
            camera.update(0.016f, true);
        }
        check_near(camera.distance(), 100.0f / 1.15f, 1.0f,
                   "zoom damps to its target after the wheel stops");
    }
    {
        config.set_camera_inertia(0);
        camera_3d camera;
        camera.set_orbit(100.0f, 0.0f, 0.0f);
        camera.zoom_notches(1.0f);
        camera.update(0.016f, true);
        check_near(camera.distance(), 100.0f / 1.15f, 0.01f,
                   "zoom applies immediately when inertia is disabled");
    }
    config.set_camera_inertia(old_inertia);
}

}

void test_player_fleet() {
    player_fleet fleet;
    int hangar_classes = 0;
    const ship_class_def* classes = ship_class_catalog();
    for (int i = 0; i < ship_class_catalog_size(); i++) {
        if (classes[i].hangar_ship) {
            hangar_classes++;
        }
    }
    check(fleet.size() == hangar_classes,
          "player fleet starts with one ship per hangar class");
    const ship_class_def* capsule = find_ship_class("capsule");
    check(capsule && !capsule->hangar_ship,
          "capsule exists outside the hangar catalog");
    check(fleet.active_index() == 0,
          "player fleet starts on the first ship");
    check(fleet.active().class_id == "corvette_glb",
          "initial active ship is the corvette");
    check(!fleet.active().weapons.empty(),
          "corvette carries the default loadout");

    bool default_loadout_fits = true;
    const ship_class_def* corvette = find_ship_class("corvette_glb");
    if (corvette) {
        for (size_t i = 0; i < fleet.active().weapons.size(); i++) {
            const weapon_def* weapon =
                find_weapon(fleet.active().weapons[i].c_str());
            default_loadout_fits = default_loadout_fits
                && weapon != nullptr
                && i < corvette->hardpoints.size()
                && weapon_fits(corvette->hardpoints[i].size, weapon->size);
        }
    }
    check(default_loadout_fits,
          "corvette default loadout fits its hardpoints in order");

    bool others_empty = true;
    bool unique_classes = true;
    for (int i = 0; i < fleet.size(); i++) {
        if (fleet.at(i).class_id == "corvette_glb") {
            continue;
        }
        if (!fleet.at(i).weapons.empty()) {
            others_empty = false;
        }
        for (int j = 0; j < i; j++) {
            if (fleet.at(i).class_id == fleet.at(j).class_id) {
                unique_classes = false;
            }
        }
    }
    check(others_empty, "other hangar ships start with empty loadouts");
    check(unique_classes, "hangar ships have distinct class ids");
    bool all_at_kepler = true;
    for (int i = 0; i < fleet.size(); i++) {
        if (fleet.at(i).station != scene_id::station) {
            all_at_kepler = false;
        }
    }
    check(all_at_kepler,
          "initial fleet ships are parked at the Kepler station");
    check(player_fleet_ships_at(fleet, scene_id::station) == fleet.size()
              && player_fleet_ships_at(fleet, scene_id::cygnus_relay) == 0,
          "ships are counted only at their parked station");
    check(fleet.add_ship("corvette_glb", scene_id::cygnus_relay)
              && fleet.at(fleet.size() - 1).station == scene_id::cygnus_relay
              && player_fleet_ships_at(fleet, scene_id::cygnus_relay) == 1,
          "a ship can be added parked at another station");
    check(!fleet.add_ship("corvette_glb", scene_id::fleet),
          "non-station scenes cannot park ships");
    check(fleet.remove(fleet.size() - 1),
          "the relocated ship can be removed again");

    check(!fleet.set_active(-1), "negative active index is rejected");
    check(!fleet.set_active(fleet.size()), "out of range active index is rejected");
    check(fleet.set_active(1), "valid active index switches ships");
    check(fleet.active_index() == 1, "active index reflects the switch");
    check(fleet.active().class_id == fleet.at(1).class_id,
          "active ship follows the selected entry");

    fleet.at(0).weapons = { "autocannon_s" };
    check(fleet.at(1).weapons.empty() && fleet.at(0).weapons.size() == 1,
          "hangar entries keep independent loadouts");

    const int before = fleet.size();
    check(fleet.remove(0), "a destroyed ship can be removed from the fleet");
    check(fleet.size() == before - 1,
          "removing a ship shrinks the hangar");
    check(fleet.add_ship("corvette_glb"),
          "a replacement hangar ship can be added");
    check(!fleet.add_ship("capsule"),
          "non-hangar classes cannot enter the fleet");
    check(fleet.has_active() && fleet.active_index() == 0,
          "removing a lower-index ship keeps the active ship selected");

    player_fleet cleared;
    check(cleared.set_active(1), "a second ship can become active");
    check(cleared.remove(1), "an active ship can be removed");
    check(!cleared.has_active() && cleared.active_index() == -1,
          "removing the active ship leaves no ship selected");
    check(cleared.size() > 0 && cleared.remove(0),
          "a further removal succeeds with no active ship");
    check(!cleared.has_active(),
          "removing a ship while none is selected keeps none selected");

    player_fleet restored;
    restored.replace_ships(cleared.ships(), -1);
    check(!restored.has_active(),
          "replace_ships accepts the no-active sentinel");
    restored.replace_ships(cleared.ships(), 0);
    check(restored.has_active() && restored.active_index() == 0,
          "replace_ships restores a valid active index");
}

void test_wreck_loot() {
    const ship_class_def* corvette = find_ship_class("corvette_glb");
    check(corvette != nullptr, "loot tests find the corvette class");
    if (!corvette) {
        return;
    }
    const std::vector<cargo_entry> a = roll_wreck_loot(*corvette, 42);
    const std::vector<cargo_entry> b = roll_wreck_loot(*corvette, 42);
    check(!a.empty(), "destroyed ships roll some wreck loot");
    check(cargo_count(a, "iron_ingot") == cargo_count(b, "iron_ingot")
              && a.size() == b.size(),
          "wreck loot is deterministic for a seed");
    const std::vector<cargo_entry> salvage =
        roll_wreck_salvage(*corvette, 42);
    check(cargo_count(salvage, "metal_scraps") > 0,
          "destroyed ships leave salvageable metal scraps");
    const ship_class_def* capsule = find_ship_class("capsule");
    check(capsule && roll_wreck_loot(*capsule, 42).empty()
              && roll_wreck_salvage(*capsule, 42).empty(),
          "capsules leave no wreck loot");
}

void test_player_fleet_fitting() {
    player_fleet fleet;
    player_ship_state& corvette = fleet.at(0);
    check(corvette.class_id == "corvette_glb", "slot tests start on the corvette");

    check(player_fleet_fit_weapon(corvette, 0, "autocannon_s"),
          "a fitting weapon replaces the slot");
    check(corvette.weapons[0] == "autocannon_s",
          "fitted weapon id is stored in the ship state");
    check(!player_fleet_fit_weapon(corvette, 0, "railgun_m"),
          "a medium weapon is rejected by a small hardpoint");
    check(corvette.weapons[0] == "autocannon_s",
          "a rejected fit leaves the slot unchanged");
    check(!player_fleet_fit_weapon(corvette, 0, "no_such_weapon"),
          "unknown weapon ids are rejected");
    check(!player_fleet_fit_weapon(corvette, -1, "pulse_laser_s"),
          "negative slot indices are rejected");
    const ship_class_def* corvette_class = find_ship_class("corvette_glb");
    const int corvette_slots = corvette_class
        ? static_cast<int>(corvette_class->hardpoints.size())
        : 0;
    check(!player_fleet_fit_weapon(corvette, corvette_slots, "pulse_laser_s"),
          "slot index at the hardpoint count is rejected");

    check(player_fleet_clear_weapon(corvette, 0), "clearing a fitted slot works");
    check(corvette.weapons[0].empty(), "cleared slot becomes empty");
    check(!player_fleet_clear_weapon(corvette, corvette_slots),
          "clearing an out-of-range slot is rejected");

    player_ship_state& destroyer = fleet.at(1);
    check(player_fleet_fit_weapon(destroyer, 0, "railgun_m"),
          "a medium weapon fits a destroyer's medium hardpoint");
    check(player_fleet_fit_weapon(destroyer, 2, "autocannon_s"),
          "a small weapon fits a small hardpoint");
    check(!player_fleet_fit_weapon(destroyer, 0, "beam_lance_c"),
          "a capital weapon is rejected by a medium hardpoint");
    check(!player_fleet_fit_weapon(destroyer, 0, "autocannon_s"),
          "a small weapon is rejected by a larger hardpoint");
    check(destroyer.weapons[0] == "railgun_m",
          "rejected capital fit keeps the destroyer's loadout");

    player_ship_state short_state;
    short_state.class_id = "corvette_glb";
    check(player_fleet_fit_weapon(short_state, 5, "pulse_laser_s"),
          "fitting into a slot past a short weapons list works");
    check(short_state.weapons.size() == static_cast<size_t>(corvette_slots),
          "weapons list grows to the full hardpoint count");
    bool earlier_empty = true;
    for (int i = 0; i < 5; i++) {
        earlier_empty = earlier_empty && short_state.weapons[i].empty();
    }
    check(earlier_empty, "grown slots before the fitted one stay empty");
    check(player_fleet_clear_weapon(short_state, 5),
          "clearing a grown slot works");
    check(short_state.weapons[5].empty(), "grown slot becomes empty after clear");
}

void test_player_fleet_cargo() {
    player_fleet fleet;
    bool all_empty = true;
    for (int i = 0; i < fleet.size(); i++) {
        all_empty = all_empty && fleet.at(i).cargo.empty();
    }
    check(all_empty, "every hangar ship starts with an empty hold");

    player_ship_state& corvette = fleet.at(0);
    check(player_fleet_add_cargo(corvette, "pulse_laser_s", 2),
          "cargo accepts a known weapon item");
    check(player_fleet_add_cargo(corvette, "pulse_laser_s", 3),
          "adding the same item stacks its count");
    check(corvette.cargo.size() == 1
              && player_fleet_cargo_count(corvette, "pulse_laser_s") == 5,
          "stacked cargo merges into one entry");
    check(player_fleet_add_cargo(corvette, "autocannon_s", 1),
          "a second item adds another entry");
    check(corvette.cargo.size() == 2,
          "distinct cargo items keep separate entries");
    check(!player_fleet_add_cargo(corvette, "no_such_weapon", 1),
          "unknown cargo ids are rejected");
    check(!player_fleet_add_cargo(corvette, "pulse_laser_s", 0),
          "zero cargo counts are rejected");
    check(!player_fleet_add_cargo(corvette, "pulse_laser_s", -2),
          "negative cargo counts are rejected");
    check(fleet.at(1).cargo.empty(),
          "cargo is stored per ship, not shared across the fleet");

    check(player_fleet_remove_cargo(corvette, "pulse_laser_s", 2),
          "removing part of a cargo stack works");
    check(player_fleet_cargo_count(corvette, "pulse_laser_s") == 3,
          "partial cargo removal leaves the remaining count");
    check(!player_fleet_remove_cargo(corvette, "pulse_laser_s", 4),
          "removing more than the stored count is rejected");
    check(player_fleet_cargo_count(corvette, "pulse_laser_s") == 3,
          "rejected removal leaves the cargo count unchanged");
    check(player_fleet_remove_cargo(corvette, "pulse_laser_s", 3),
          "removing the last of a stack works");
    check(player_fleet_cargo_count(corvette, "pulse_laser_s") == 0
              && corvette.cargo.size() == 1,
          "emptied cargo entries are removed");
    check(!player_fleet_remove_cargo(corvette, "pulse_laser_s", 1),
          "removing a missing cargo item is rejected");
    check(player_fleet_add_cargo(corvette, "iron_ore", 3),
          "cargo accepts iron ore");
    check(player_fleet_add_cargo(corvette, "titanium_ore", 2),
          "cargo accepts titanium ore");
    check(player_fleet_cargo_count(corvette, "iron_ore") == 3
              && player_fleet_cargo_count(corvette, "titanium_ore") == 2,
          "ore stacks keep their own counts");
}

void test_station_storage() {
    station_storage storage;
    check(storage.cargo(scene_id::station).empty(),
          "stations start with an empty storage");
    check(storage.cargo(scene_id::cygnus_relay).empty(),
          "unrelated stations start with an empty storage");

    check(storage.add_cargo(scene_id::station, "pulse_laser_s", 2),
          "station storage accepts a known item");
    check(storage.add_cargo(scene_id::station, "pulse_laser_s", 3),
          "station storage stacks matching items");
    check(storage.cargo_count(scene_id::station, "pulse_laser_s") == 5,
          "station storage reports stacked counts");
    check(storage.cargo(scene_id::station).size() == 1,
          "station storage keeps one entry per item");
    check(storage.cargo(scene_id::cygnus_relay).empty(),
          "station storage is kept per station");
    check(!storage.add_cargo(scene_id::station, "no_such_weapon", 1),
          "station storage rejects unknown items");
    check(!storage.add_cargo(scene_id::station, "pulse_laser_s", 0),
          "station storage rejects zero counts");

    check(storage.remove_cargo(scene_id::station, "pulse_laser_s", 2),
          "station storage removes part of a stack");
    check(storage.cargo_count(scene_id::station, "pulse_laser_s") == 3,
          "station storage keeps the remaining count");
    check(!storage.remove_cargo(scene_id::station, "pulse_laser_s", 4),
          "station storage rejects removing more than stored");
    check(storage.remove_cargo(scene_id::station, "pulse_laser_s", 3),
          "station storage removes the rest of a stack");
    check(storage.cargo(scene_id::station).empty(),
          "emptied station storage drops the entry");
    check(!storage.remove_cargo(scene_id::cygnus_relay, "pulse_laser_s", 1),
          "removing from an empty station storage is rejected");
    check(storage.add_cargo(scene_id::station, "titanium_ore", 4),
          "station storage accepts titanium ore");
    check(storage.cargo_count(scene_id::station, "titanium_ore") == 4,
          "station storage reports ore counts");
}

void test_economy() {
    const item_def* iron_ore = find_item("iron_ore");
    const item_def* iron_ingot = find_item("iron_ingot");
    const item_def* laser = find_item("pulse_laser_s");
    check(iron_ore && iron_ore->kind == item_kind::ore,
          "economy catalog contains raw ore");
    check(iron_ingot && iron_ingot->kind == item_kind::refined,
          "economy catalog contains refined metal");
    check(laser && laser->kind == item_kind::weapon,
          "economy catalog contains weapon modules");
    int hangar_classes = 0;
    const ship_class_def* classes = ship_class_catalog();
    for (int i = 0; i < ship_class_catalog_size(); i++) {
        if (classes[i].hangar_ship) {
            hangar_classes++;
        }
    }
    check(item_catalog_size() >= 6 + 2 * weapon_catalog_size()
                                + hangar_classes,
          "economy catalog covers materials, weapons, ships and blueprints");
    const item_def* scraps = find_item("metal_scraps");
    check(scraps && scraps->kind == item_kind::salvage,
          "economy catalog contains salvage materials");
    const item_def* blueprint = find_item("bp_pulse_laser_s");
    check(blueprint && blueprint->kind == item_kind::blueprint,
          "economy catalog contains weapon blueprints");
    check(find_item("bp_corvette_glb") != nullptr,
          "economy catalog contains ship blueprints");
    const item_def* light_drone = find_item("light_drone");
    const item_def* mining_drone = find_item("mining_drone");
    check(light_drone && light_drone->kind == item_kind::drone
              && light_drone->buy_price > 0
              && light_drone->sell_price > 0
              && mining_drone && mining_drone->kind == item_kind::drone
              && mining_drone->buy_price > light_drone->buy_price,
          "economy catalog trades combat and mining drone items");
    check(blueprint_recipe_count()
              == weapon_catalog_size() + hangar_classes,
          "every weapon and hangar ship has one blueprint recipe");
    const blueprint_recipe* recipe =
        find_blueprint_recipe("bp_pulse_laser_s");
    check(recipe && recipe->iron_ingots > 0
              && recipe->titanium_ingots > 0 && recipe->seconds > 0.0f,
          "blueprints define ingot costs and production time");
    check(!find_item("no_such_item"), "economy catalog rejects unknown items");
    check(iron_ingot && iron_ingot->sell_price > iron_ore->sell_price,
          "refined metal is worth more than its raw ore");

    check(market_fee(1000, 30) == 30 && market_tax(1000, 20) == 20,
          "broker fee and sales tax use per-mille rates");
    reputation_state rep;
    reputation_state_init(rep);

    {
        station_storage storage;
        int aurels = 10000;
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "iron_ore");
        check(quote.bid_price > 0 && quote.ask_price > quote.bid_price,
              "market maker quotes both sides around the base price");
        const int ask = quote.ask_price;
        const int cost = ask * 10;
        const int before = aurels;
        check(market_place_order(market, storage, aurels, scene_id::station,
                                 "iron_ore", order_side::buy, ask, 10, rep),
              "buy order fills against the market maker ask");
        check(storage.cargo_count(scene_id::station, "iron_ore") == 10
                  && aurels == before - cost - market_fee(cost, 30)
                  && market_player_orders(market, scene_id::station).empty(),
              "instant buy pays price plus broker fee and stores the goods");
        const int balance = aurels;
        check(!market_place_order(market, storage, aurels, scene_id::station,
                                  "iron_ore", order_side::buy, 1000000, 1,
                                  rep),
              "orders the player cannot fund are rejected");
        check(aurels == balance
                  && storage.cargo_count(scene_id::station, "iron_ore") == 10,
              "rejected orders leave balance and storage unchanged");
        check(!market_can_place(market, storage, aurels, scene_id::station,
                                "bogus", order_side::buy, 1, 1, rep),
              "market rejects unknown items");
    }

    {
        station_storage storage;
        int aurels = 10000;
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "iron_ore");
        const int before = aurels;
        const int cost = quote.ask_price;
        check(market_trade_now(market, storage, aurels, scene_id::station,
                               "iron_ore", order_side::buy, 1, rep),
              "instant buy fills at the best ask without placing an order");
        check(aurels == before - cost
                  && storage.cargo_count(scene_id::station, "iron_ore") == 1
                  && market_player_orders(market, scene_id::station).empty()
                  && market.history.size() == 1
                  && market.history[0].side == order_side::buy
                  && market.history[0].price == quote.ask_price
                  && market.history[0].quantity == 1
                  && market.history[0].item_id == "iron_ore",
              "instant buy records one trade at the displayed ask price");
        check(!market_can_trade_now(market, storage, aurels, scene_id::station,
                                    "iron_ore", order_side::buy,
                                    quote.ask_quantity + 1, rep)
                  && !market_trade_now(market, storage, aurels,
                                       scene_id::station, "iron_ore",
                                       order_side::buy,
                                       quote.ask_quantity + 1, rep),
              "instant buy is capped by the best ask quantity");
        const int bid_before = aurels;
        const int proceeds = quote.bid_price;
        check(market_trade_now(market, storage, aurels, scene_id::station,
                               "iron_ore", order_side::sell, 1, rep)
                  && aurels == bid_before + proceeds
                        - market_tax(proceeds, 20)
                  && storage.cargo_count(scene_id::station, "iron_ore") == 0
                  && market.history.size() == 2
                  && market.history[1].side == order_side::sell,
              "instant sell fills at the best bid with sales tax");
    }

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "iron_ingot", 3);
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "iron_ingot");
        const int bid = quote.bid_price;
        int aurels = 100;
        const int before = aurels;
        const int proceeds = bid * 2;
        check(market_place_order(market, storage, aurels, scene_id::station,
                                 "iron_ingot", order_side::sell, bid, 2, rep),
              "sell order fills against the market maker bid");
        check(aurels == before - market_fee(proceeds, 30) + proceeds
                      - market_tax(proceeds, 20)
                  && storage.cargo_count(scene_id::station, "iron_ingot") == 1,
              "selling credits aurels minus tax and removes the goods");
        const int balance = aurels;
        check(!market_place_order(market, storage, aurels, scene_id::station,
                                  "iron_ingot", order_side::sell, bid, 2, rep),
              "market rejects selling more than station storage holds");
        check(aurels == balance
                  && storage.cargo_count(scene_id::station, "iron_ingot") == 1,
              "rejected sale leaves balance and storage unchanged");
    }

    {
        station_storage storage;
        int aurels = 10000;
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "iron_ore");
        const int ask = quote.ask_price;
        const int want = quote.ask_quantity + 10;
        check(market_place_order(market, storage, aurels, scene_id::station,
                                 "iron_ore", order_side::buy, ask, want, rep),
              "a buy order larger than the best ask level partially fills");
        const std::vector<const market_order*> resting =
            market_player_orders(market, scene_id::station);
        check(resting.size() == 1 && resting[0]->quantity == 10
                  && resting[0]->price == ask
                  && storage.cargo_count(scene_id::station, "iron_ore")
                      == quote.ask_quantity,
              "unfilled remainder rests on the order book");
        const int balance = aurels;
        const uint32_t order_id = resting[0]->id;
        check(market_cancel_order(market, storage, aurels, scene_id::station,
                                  order_id)
                  && aurels == balance + ask * 10
                  && market_player_orders(market, scene_id::station).empty(),
              "cancelling an order refunds its remaining escrow");
    }

    {
        station_storage storage;
        int aurels = 5000;
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "iron_ore");
        const int low = std::max(1, quote.bid_price - 5);
        const int value = low * 5;
        const int fee = market_fee(value, 30);
        const int before = aurels;
        check(market_place_order(market, storage, aurels, scene_id::station,
                                 "iron_ore", order_side::buy, low, 5, rep)
                  && market_player_orders(market, scene_id::station).size() == 1
                  && aurels == before - value - fee
                  && market_quote_for(market, scene_id::station, "iron_ore")
                         .bid_price == quote.bid_price,
              "a resting buy order escrows aurels without moving the book");
        market_advance(market, storage, aurels, rep,
                       kMarketOrderLifetimeSeconds + 1.0);
        check(market_player_orders(market, scene_id::station).empty()
                  && aurels == before - fee,
              "expired orders refund escrow but not the broker fee");
    }

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "iron_ore", 5);
        check(refinery_batches(storage, scene_id::station, "iron_ore") == 2,
              "refinery reports whole batches available");
        check(refinery_refine_all(storage, scene_id::station, "iron_ore") == 2,
              "refinery converts every whole ore batch");
        check(storage.cargo_count(scene_id::station, "iron_ore") == 1
                  && storage.cargo_count(scene_id::station, "iron_ingot") == 2,
              "refining consumes ore and adds ingots");
        check(refinery_refine_all(storage, scene_id::station, "iron_ore") == 0,
              "refinery skips when no whole batch remains");
    }

    {
        station_storage storage;
        manufacturing_state manufacturing;
        const blueprint_recipe* bp =
            find_blueprint_recipe("bp_pulse_laser_s");
        check(!manufacturing_can_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry refuses a job without blueprint and ingots");
        storage.add_cargo(scene_id::station, "iron_ingot", bp->iron_ingots);
        storage.add_cargo(
            scene_id::station, "titanium_ingot", bp->titanium_ingots);
        check(!manufacturing_can_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry requires the blueprint in station storage");
        storage.add_cargo(scene_id::station, "bp_pulse_laser_s", 1);
        check(manufacturing_can_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry accepts a job with blueprint and materials");
        check(manufacturing_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry starts a manufacturing job");
        check(storage.cargo_count(scene_id::station, "iron_ingot") == 0
                  && storage.cargo_count(
                         scene_id::station, "titanium_ingot") == 0
                  && storage.cargo_count(
                         scene_id::station, "bp_pulse_laser_s") == 1,
              "starting consumes ingots and keeps the reusable blueprint");
        check(!manufacturing_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry allows only one active job");
        manufacturing_update(manufacturing, bp->seconds * 0.5f);
        check(!manufacturing_ready(manufacturing, scene_id::station)
                  && manufacturing_claim(
                         manufacturing, storage, scene_id::station) == 0,
              "industry withholds output until the job finishes");
        manufacturing_update(manufacturing, bp->seconds);
        check(manufacturing_ready(manufacturing, scene_id::station),
              "industry job becomes ready after its duration");
        check(manufacturing_claim(
                  manufacturing, storage, scene_id::station) == 1
                  && storage.cargo_count(
                         scene_id::station, "pulse_laser_s") == 1,
              "claiming adds the finished weapon to station storage");
        check(!manufacturing.job.active
                  && manufacturing_claim(
                         manufacturing, storage, scene_id::station) == 0,
              "claiming clears the job and cannot repeat");
        storage.add_cargo(scene_id::station, "iron_ingot", bp->iron_ingots);
        storage.add_cargo(
            scene_id::station, "titanium_ingot", bp->titanium_ingots);
        check(manufacturing_start(
                  manufacturing, storage, scene_id::station,
                  "bp_pulse_laser_s"),
              "industry can start another job after claiming");
        manufacturing_update(manufacturing, bp->seconds);
        check(manufacturing_claim(
                  manufacturing, storage, scene_id::cygnus_relay) == 0
                  && manufacturing.job.active,
              "industry rejects claiming a job at another station");
    }

    {
        station_storage storage;
        manufacturing_state manufacturing;
        player_fleet fleet;
        const int before = fleet.size();
        const blueprint_recipe* bp =
            find_blueprint_recipe("bp_corvette_glb");
        check(bp && bp->damaged_components > 0 && bp->seconds > 0.0f,
              "ship blueprints define salvage components and build time");
        if (bp) {
            storage.add_cargo(scene_id::station, "bp_corvette_glb", 1);
            storage.add_cargo(scene_id::station, "iron_ingot",
                              bp->iron_ingots);
            storage.add_cargo(scene_id::station, "titanium_ingot",
                              bp->titanium_ingots);
            storage.add_cargo(scene_id::station, "damaged_components",
                              bp->damaged_components);
            check(manufacturing_can_start(
                      manufacturing, storage, scene_id::station,
                      "bp_corvette_glb"),
                  "shipyard accepts a ship job with salvage components");
            check(manufacturing_start(
                      manufacturing, storage, scene_id::station,
                      "bp_corvette_glb"),
                  "shipyard starts a ship manufacturing job");
            check(storage.cargo_count(
                      scene_id::station, "damaged_components") == 0,
                  "ship manufacturing consumes salvage components");
            manufacturing_update(manufacturing, bp->seconds);
            check(manufacturing_claim(
                      manufacturing, storage, scene_id::station, nullptr) == 0
                      && manufacturing.job.active,
                  "ship claim requires a hangar to receive the hull");
            check(manufacturing_claim(
                      manufacturing, storage, scene_id::station, &fleet) == 1
                      && fleet.size() == before + 1
                      && fleet.at(fleet.size() - 1).class_id
                          == "corvette_glb",
                  "claiming a ship adds it to the hangar");
            check(!manufacturing.job.active,
                  "claiming a ship clears the job");
            check(storage.cargo_count(scene_id::station, "corvette_glb") == 0,
                  "ship output is not stored as station cargo");
        }
    }

    {
        player_ship_state ship;
        ship.class_id = "corvette_glb";
        station_storage storage;
        check(player_fleet_add_cargo(ship, "iron_ore", 4),
              "ship hold accepts iron ore");
        check(player_fleet_add_cargo(ship, "iron_ingot", 2),
              "ship hold accepts refined metal");
        check(storage.transfer_from_ship(
                  scene_id::station, ship, "iron_ore", 3),
              "ship cargo transfers into station storage");
        check(player_fleet_cargo_count(ship, "iron_ore") == 1
                  && storage.cargo_count(scene_id::station, "iron_ore") == 3,
              "ship-to-station transfer moves the exact count");
        check(!storage.transfer_from_ship(
                  scene_id::station, ship, "iron_ore", 2),
              "ship-to-station transfer rejects more than the hold has");
        check(player_fleet_cargo_count(ship, "iron_ore") == 1
                  && storage.cargo_count(scene_id::station, "iron_ore") == 3,
              "rejected transfer leaves both inventories unchanged");
        check(storage.transfer_to_ship(
                  scene_id::station, ship, "iron_ore", 2),
              "station storage transfers back into ship cargo");
        check(player_fleet_cargo_count(ship, "iron_ore") == 3
                  && storage.cargo_count(scene_id::station, "iron_ore") == 1,
              "station-to-ship transfer moves the exact count");
        check(!storage.transfer_to_ship(
                  scene_id::station, ship, "iron_ore", 2),
              "station-to-ship transfer rejects more than storage has");
    }
}

void test_contracts() {
    int ingot_offer = -1;
    int salvage_buy = -1;
    int ore_haul = -1;
    const int count = contract_definition_count();
    for (int i = 0; i < count; i++) {
        const contract_def& def = contract_definitions()[i];
        if (TextIsEqual(def.id, "kepler_ingot_offer")) {
            ingot_offer = i;
        } else if (TextIsEqual(def.id, "kepler_salvage_buy")) {
            salvage_buy = i;
        } else if (TextIsEqual(def.id, "kepler_ore_haul")) {
            ore_haul = i;
        }
    }
    check(ingot_offer >= 0 && salvage_buy >= 0 && ore_haul >= 0,
          "contract board defines item exchange and courier offers");

    {
        station_storage storage;
        int aurels = 1000;
        contract_state contracts;
        contract_state_init(contracts);
        reputation_state rep;
        reputation_state_init(rep);
        check(contract_visible_at(contracts, scene_id::station, ingot_offer)
                  && !contract_visible_at(
                         contracts, scene_id::cygnus_relay, ingot_offer),
              "item exchange contracts are offered at their station");
        check(!contract_can_accept(contracts, storage, aurels, rep,
                                   scene_id::station, ingot_offer),
              "standing-gated contracts start locked");
        reputation_add(rep, faction_id::verge, 10);
        check(contract_can_accept(contracts, storage, aurels, rep,
                                  scene_id::station, ingot_offer)
                  && contract_accept(contracts, storage, aurels, rep,
                                     scene_id::station, ingot_offer),
              "item exchange buy contract settles immediately");
        check(aurels == 580
                  && storage.cargo_count(scene_id::station, "iron_ingot") == 20
                  && contract_entry_for(contracts, ingot_offer).status
                      == contract_status::completed,
              "buying via contract delivers items and deducts aurels");
        check(!contract_can_accept(contracts, storage, aurels, rep,
                                   scene_id::station, ingot_offer),
              "a completed contract restocks before it can repeat");
        contract_advance(contracts, kContractRestockSeconds + 1.0f);
        check(contract_entry_for(contracts, ingot_offer).status
                  == contract_status::available,
              "completed contracts restock after their cooldown");
    }

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "damaged_components", 4);
        int aurels = 10;
        contract_state contracts;
        contract_state_init(contracts);
        reputation_state rep;
        reputation_state_init(rep);
        check(contract_accept(contracts, storage, aurels, rep,
                              scene_id::station, salvage_buy)
                  && aurels == 160
                  && storage.cargo_count(
                         scene_id::station, "damaged_components") == 1,
              "item exchange sell contract swaps storage goods for aurels");
        station_storage empty;
        contract_state fresh;
        contract_state_init(fresh);
        int broke = 1000;
        check(!contract_can_accept(fresh, empty, broke, rep,
                                   scene_id::station, salvage_buy),
              "sell contracts require the goods in station storage");
    }

    {
        station_storage storage;
        int aurels = 1000;
        contract_state contracts;
        contract_state_init(contracts);
        reputation_state rep;
        reputation_state_init(rep);
        check(contract_accept(contracts, storage, aurels, rep,
                              scene_id::station, ore_haul),
              "courier contract issues cargo and takes collateral");
        check(aurels == 850
                  && storage.cargo_count(scene_id::station, "iron_ore") == 10
                  && contract_entry_for(contracts, ore_haul).status
                      == contract_status::active,
              "courier accept secures collateral and loads the haul");
        check(contract_visible_at(contracts, scene_id::cygnus_relay, ore_haul),
              "active courier contracts appear at their destination");
        check(!contract_can_complete(contracts, storage, rep,
                                     scene_id::cygnus_relay, ore_haul),
              "courier delivery needs the cargo at the destination");
        storage.add_cargo(scene_id::cygnus_relay, "iron_ore", 10);
        check(contract_can_complete(contracts, storage, rep,
                                    scene_id::cygnus_relay, ore_haul)
                  && contract_complete(contracts, storage, aurels, rep,
                                       scene_id::cygnus_relay, ore_haul),
              "courier delivery completes at the destination");
        check(aurels == 1300
                  && storage.cargo_count(scene_id::cygnus_relay, "iron_ore")
                      == 0
                  && contract_entry_for(contracts, ore_haul).status
                      == contract_status::completed
                  && reputation_standing(rep, faction_id::verge) == 3,
              "courier delivery pays reward, refunds collateral and raises standing");
    }

    {
        station_storage storage;
        int aurels = 1000;
        contract_state contracts;
        contract_state_init(contracts);
        reputation_state rep;
        reputation_state_init(rep);
        check(contract_accept(contracts, storage, aurels, rep,
                              scene_id::station, ore_haul),
              "a courier contract can be accepted again in a fresh state");
        contract_advance(contracts, 1801.0f);
        check(contract_entry_for(contracts, ore_haul).status
                  == contract_status::completed
                  && aurels == 850,
              "expired courier contracts forfeit collateral");
        contract_advance(contracts, kContractRestockSeconds + 1.0f);
        check(contract_entry_for(contracts, ore_haul).status
                  == contract_status::available,
              "failed courier contracts restock after cooldown");
    }
}

void test_reputation() {
    check(faction_count() == 3, "three factions are defined");
    const faction_def* defs = faction_definitions();
    bool names_valid = defs != nullptr;
    for (int i = 0; names_valid && i < faction_count(); i++) {
        names_valid = defs[i].name && defs[i].name[0] != '\0'
            && defs[i].short_name && defs[i].short_name[0] != '\0';
    }
    check(names_valid, "every faction has a full and short name");

    reputation_state rep;
    reputation_state_init(rep);
    check(reputation_standing(rep, faction_id::verge) == 0
              && reputation_standing(rep, faction_id::cygnus) == 0
              && reputation_standing(rep, faction_id::marauders) == 0,
          "standing starts neutral with every faction");
    check(faction_for_station(scene_id::station) == faction_id::verge
              && faction_for_station(scene_id::cygnus_relay)
                  == faction_id::cygnus,
          "stations belong to their faction");
    check(faction_for_site(scene_id::fleet) == faction_id::verge
              && faction_for_site(scene_id::cygnus_relay)
                  == faction_id::cygnus,
          "sites map to their system owner");

    check(reputation_add(rep, faction_id::verge, 250)
              && reputation_standing(rep, faction_id::verge)
                  == kReputationMax,
          "standing clamps to the top of the scale");
    check(!reputation_add(rep, faction_id::verge, 10),
          "clamped additions report no change");
    reputation_add(rep, faction_id::marauders, -250);
    check(reputation_standing(rep, faction_id::marauders)
              == kReputationMin,
          "standing clamps to the bottom of the scale");

    reputation_state neutral;
    reputation_state_init(neutral);
    check(reputation_ship_relation(neutral, faction_id::verge,
                                   ship_relation::friendly)
              == ship_relation::friendly,
          "neutral standing keeps the ship's base relation");
    check(reputation_ship_relation(neutral, faction_id::marauders,
                                   ship_relation::hostile)
              == ship_relation::hostile,
          "marauders stay hostile at neutral standing");
    reputation_state feared;
    reputation_state_init(feared);
    reputation_add(feared, faction_id::verge, -50);
    check(reputation_ship_relation(feared, faction_id::verge,
                                   ship_relation::friendly)
              == ship_relation::hostile
              && reputation_refuses_service(feared, faction_id::verge),
          "standing at -5.0 turns ships hostile and refuses station service");
    reputation_add(feared, faction_id::verge, 1);
    check(reputation_ship_relation(feared, faction_id::verge,
                                   ship_relation::friendly)
              == ship_relation::friendly
              && !reputation_refuses_service(feared, faction_id::verge),
          "standing just above -5.0 keeps station service open");
    reputation_state liked;
    reputation_state_init(liked);
    reputation_add(liked, faction_id::verge, 50);
    check(reputation_ship_relation(liked, faction_id::verge,
                                   ship_relation::neutral)
              == ship_relation::friendly,
          "standing at +5.0 makes faction ships friendly");

    check(reputation_broker_fee_permille(neutral, scene_id::station) == 30
              && reputation_sales_tax_permille(neutral, scene_id::station)
                  == 20,
          "neutral standing uses the base broker fee and sales tax");
    reputation_state high;
    reputation_state_init(high);
    reputation_add(high, faction_id::verge, 100);
    check(reputation_broker_fee_permille(high, scene_id::station) == 10
              && reputation_sales_tax_permille(high, scene_id::station)
                  == 10,
          "top standing lowers broker fee and sales tax to 1%");
    reputation_state low;
    reputation_state_init(low);
    reputation_add(low, faction_id::verge, -100);
    check(reputation_broker_fee_permille(low, scene_id::station) == 50
              && reputation_sales_tax_permille(low, scene_id::station)
                  == 30,
          "bottom standing raises broker fee and sales tax to 5% and 3%");
    check(market_fee(1000, 30) == 30 && market_fee(1000, 10) == 10
              && market_tax(1000, 20) == 20 && market_tax(1000, 30) == 30,
          "fees apply per-mille rates to trade value");

    reputation_state kills;
    reputation_state_init(kills);
    reputation_on_ship_destroyed(kills, faction_id::marauders);
    check(reputation_standing(kills, faction_id::marauders) == -5
              && reputation_standing(kills, faction_id::verge) == 1
              && reputation_standing(kills, faction_id::cygnus) == 1,
          "killing a marauder raises both system factions");
    reputation_on_ship_destroyed(kills, faction_id::verge);
    check(reputation_standing(kills, faction_id::verge) == -4
              && reputation_standing(kills, faction_id::marauders) == -4,
          "killing a verge ship lowers verge standing");

    const mission_def* missions = mission_definitions();
    int gate_clear = -1;
    for (int i = 0; i < mission_definition_count(); i++) {
        if (TextIsEqual(missions[i].id, "gate_clear")) {
            gate_clear = i;
        }
    }
    check(gate_clear >= 0 && !mission_unlocked(missions[gate_clear], neutral)
              && mission_unlocked(missions[gate_clear], liked),
          "missions gate on faction standing");
    check(mission_reward(missions[gate_clear], high)
              == missions[gate_clear].reward_aurels * 125 / 100,
          "mission rewards scale up to +25% with standing");

    station_storage storage;
    int aurels = 1000;
    market_state market;
    market_state_init(market);
    market_ensure_station(market, scene_id::station);
    reputation_add(feared, faction_id::verge, -1);
    check(!market_can_place(market, storage, aurels, scene_id::station,
                            "iron_ore", order_side::buy, 10, 1, feared),
          "a station at or below -5.0 standing refuses market orders");
    check(market_can_place(market, storage, aurels, scene_id::station,
                           "iron_ore", order_side::buy, 10, 1, neutral),
          "a neutral station accepts market orders");
}

void test_missions() {
    int fleet_index = -1;
    int supply_index = -1;
    int courier_index = -1;
    for (int i = 0; i < mission_definition_count(); i++) {
        const mission_def& def = mission_definitions()[i];
        if (TextIsEqual(def.id, "fleet_sweep")) {
            fleet_index = i;
        } else if (TextIsEqual(def.id, "iron_supply")) {
            supply_index = i;
        } else if (TextIsEqual(def.id, "titanium_run")) {
            courier_index = i;
        }
    }
    check(fleet_index >= 0 && supply_index >= 0 && courier_index >= 0,
          "mission catalog defines combat, supply and courier jobs");

    mission_state state;
    mission_state_init(state);
    station_storage storage;
    int aurels = 0;
    reputation_state rep;
    reputation_state_init(rep);

    check(mission_can_accept(state, fleet_index, rep),
          "an available mission can be accepted");
    check(mission_accept(state, fleet_index, rep),
          "accepting puts a mission into the active slot");
    check(mission_status_for(state, fleet_index, storage)
              == mission_status::active,
          "accepted combat mission starts active");
    check(!mission_can_accept(state, supply_index, rep),
          "only one mission can be active at a time");
    mission_on_hostile_destroyed(state, scene_id::gate);
    check(mission_progress(state, fleet_index, storage) == 0,
          "kills in the wrong site do not advance a combat mission");
    mission_on_hostile_destroyed(state, scene_id::fleet);
    check(mission_status_for(state, fleet_index, storage)
              == mission_status::ready,
          "kills in the target site ready the combat mission");
    check(mission_claim(state, fleet_index, storage, aurels,
                        scene_id::station, rep),
          "a ready combat mission can be claimed");
    check(aurels == mission_definitions()[fleet_index].reward_aurels
              && mission_status_for(state, fleet_index, storage)
                  == mission_status::completed,
          "claiming a combat mission pays and completes it");
    check(reputation_standing(rep, faction_id::verge) == 10,
          "claiming a mission raises standing with its faction");
    check(storage.cargo_count(scene_id::station, "damaged_components")
              == mission_definitions()[fleet_index].reward_item_count,
          "claiming grants the mission reward item");

    aurels = 0;
    check(mission_accept(state, supply_index, rep),
          "another mission can be accepted after claiming");
    storage.add_cargo(scene_id::station, "iron_ore", 10);
    check(mission_status_for(state, supply_index, storage)
              == mission_status::active,
          "supply mission waits for the full delivery");
    storage.add_cargo(scene_id::station, "iron_ore", 10);
    check(mission_progress(state, supply_index, storage) == 20
              && mission_status_for(state, supply_index, storage)
                  == mission_status::ready,
          "supply mission tracks station storage deliveries");
    const int ingots_before =
        storage.cargo_count(scene_id::station, "iron_ingot");
    const int supply_reward =
        mission_reward(mission_definitions()[supply_index], rep);
    check(mission_claim(state, supply_index, storage, aurels,
                        scene_id::station, rep),
          "a ready supply mission can be claimed");
    check(storage.cargo_count(scene_id::station, "iron_ore") == 0
              && storage.cargo_count(scene_id::station, "iron_ingot")
                  == ingots_before
                      + mission_definitions()[supply_index].reward_item_count
              && aurels == supply_reward,
          "supply claim consumes the delivery and pays the reward");

    aurels = 0;
    check(!mission_can_accept(state, courier_index, rep),
          "a standing-gated mission is locked at low standing");
    reputation_add(rep, faction_id::cygnus, 10);
    check(mission_accept(state, courier_index, rep),
          "courier mission can be accepted");
    storage.add_cargo(scene_id::cygnus_relay, "titanium_ingot", 15);
    check(mission_status_for(state, courier_index, storage)
              == mission_status::ready,
          "courier mission reads the destination station storage");
    const int courier_reward =
        mission_reward(mission_definitions()[courier_index], rep);
    check(mission_claim(state, courier_index, storage, aurels,
                        scene_id::cygnus_relay, rep)
              && storage.cargo_count(
                     scene_id::cygnus_relay, "titanium_ingot") == 0
              && storage.cargo_count(
                     scene_id::cygnus_relay, "pulse_laser_s") == 2
              && aurels == courier_reward,
          "courier claim consumes the delivery at the destination");
}

void test_exploration() {
    const signal_def* defs = signal_definitions();
    const int count = signal_definition_count();
    check(count >= 3, "exploration defines at least three signals");

    bool kinds_seen[3] = { false, false, false };
    bool signal_fields = true;
    bool systems_match = true;
    bool unique_sites = true;
    for (int i = 0; i < count; i++) {
        const signal_def& def = defs[i];
        signal_fields = signal_fields
            && def.id && def.id[0] != '\0'
            && def.name && def.name[0] != '\0'
            && def.system && def.system[0] != '\0'
            && def.cycles_required > 0
            && def.cycle_seconds > 0.0f;
        systems_match = systems_match
            && TextIsEqual(grid_def_for(def.site).system, def.system);
        for (int j = i + 1; j < count; j++) {
            unique_sites = unique_sites && defs[j].site != def.site;
        }
        if (def.kind == signal_kind::relic) kinds_seen[0] = true;
        if (def.kind == signal_kind::data) kinds_seen[1] = true;
        if (def.kind == signal_kind::combat) kinds_seen[2] = true;
        check(scan_signal_for_site(def.site) == i,
              "each exploration site maps back to its signal");
    }
    check(signal_fields, "signals carry ids, names, systems and scan timings");
    check(systems_match, "signal systems match their site grid definitions");
    check(unique_sites, "each signal points at a distinct site");
    check(kinds_seen[0] && kinds_seen[1] && kinds_seen[2],
          "the signal catalog covers relic, data and combat sites");

    int kepler_index = -1;
    int cygnus_index = -1;
    for (int i = 0; i < count; i++) {
        if (TextIsEqual(defs[i].system, "KEPLER") && kepler_index < 0) {
            kepler_index = i;
        }
        if (TextIsEqual(defs[i].system, "CYGNUS") && cygnus_index < 0) {
            cygnus_index = i;
        }
    }
    check(kepler_index >= 0 && cygnus_index >= 0,
          "signals exist in both KEPLER and CYGNUS");

    scan_state state;
    scan_state_init(state);
    check(int(state.signals.size()) == count,
          "scan state starts with one entry per signal");
    check(scan_signal_state(state, kepler_index) == signal_state::unknown
              && !scan_can_warp(state, kepler_index),
          "signals begin unknown and cannot be warped to");

    check(!scan_start_cycle(state, kepler_index, "CYGNUS"),
          "scan cycles require being in the signal's system");
    check(!scan_start_cycle(state, -1, "KEPLER")
              && !scan_start_cycle(state, count, "KEPLER"),
          "scan cycles reject invalid signal indices");
    check(scan_start_cycle(state, kepler_index, "KEPLER"),
          "a scan cycle starts in the matching system");
    check(scan_active_signal(state) == kepler_index,
          "the active scan cycle tracks its signal");
    check(!scan_start_cycle(state, kepler_index, "KEPLER"),
          "only one scan cycle runs at a time");

    const float cycle_seconds = defs[kepler_index].cycle_seconds;
    scan_update(state, cycle_seconds * 0.5f, "KEPLER");
    check_near(scan_signal_progress(state, kepler_index), 0.0f, 1e-5f,
               "scan progress waits for a full cycle");
    check_near(scan_cycle_progress(state), 0.5f, 0.01f,
               "cycle progress reports elapsed scan time");
    scan_update(state, cycle_seconds * 0.5f + 0.01f, "KEPLER");
    check_near(scan_signal_progress(state, kepler_index),
               1.0f / float(defs[kepler_index].cycles_required), 1e-4f,
               "a finished cycle advances scan strength");
    check(scan_active_signal(state) == -1,
          "the scan cycle ends after one full cycle");

    for (int c = 1; c < defs[kepler_index].cycles_required; c++) {
        check(scan_start_cycle(state, kepler_index, "KEPLER"),
              "another scan cycle can start on the same signal");
        scan_update(state, cycle_seconds, "KEPLER");
    }
    check(scan_signal_state(state, kepler_index) == signal_state::resolved,
          "enough cycles resolve the signal");
    check_near(scan_signal_progress(state, kepler_index), 1.0f, 1e-4f,
               "a resolved signal sits at full scan strength");
    check(scan_can_warp(state, kepler_index),
          "resolved signals can be warped to");
    check(!scan_start_cycle(state, kepler_index, "KEPLER"),
          "resolved signals reject further scan cycles");

    scan_complete_signal(state, kepler_index);
    check(scan_signal_state(state, kepler_index) == signal_state::completed
              && !scan_can_warp(state, kepler_index),
          "completing a site removes its signal from warp targets");

    check(scan_start_cycle(state, cygnus_index, "CYGNUS"),
          "a Cygnus signal can start scanning in Cygnus");
    scan_update(state, 1.0f, "KEPLER");
    check(scan_active_signal(state) == -1
              && scan_signal_progress(state, cygnus_index) == 0.0f,
          "leaving the system cancels the active scan cycle");

    int system_indices[16];
    const int kepler_count =
        scan_signals_in_system("KEPLER", system_indices, 16);
    check(kepler_count >= 1
              && scan_signals_in_system("UNKNOWN", system_indices, 16) == 0,
          "signal listing filters by system");

    const std::vector<cargo_entry> relic_a = roll_container_loot(false, 77u);
    const std::vector<cargo_entry> relic_b = roll_container_loot(false, 77u);
    bool has_relic = false;
    bool deterministic = relic_a.size() == relic_b.size();
    for (size_t i = 0; i < relic_a.size(); i++) {
        if (relic_a[i].item_id == "relic_artifact") {
            has_relic = true;
        }
        if (deterministic) {
            deterministic = relic_a[i].item_id == relic_b[i].item_id
                && relic_a[i].count == relic_b[i].count;
        }
    }
    check(has_relic, "relic caches drop a relic artifact");
    check(deterministic, "container loot is deterministic for a seed");
    const std::vector<cargo_entry> data_loot =
        roll_container_loot(true, 78u);
    bool has_data = false;
    for (const cargo_entry& entry : data_loot) {
        if (entry.item_id == "data_artifact") {
            has_data = true;
        }
    }
    check(has_data, "data caches drop a data artifact");
    const item_def* relic_item = find_item("relic_artifact");
    const item_def* data_item = find_item("data_artifact");
    check(relic_item && data_item
              && relic_item->kind == item_kind::artifact
              && data_item->kind == item_kind::artifact,
          "artifact items are listed in the economy catalog");
}

void test_probes_and_anomalies() {
    const item_def* probe = find_item("probe_core");
    check(probe && probe->kind == item_kind::probe
              && probe->buy_price == 40 && probe->sell_price == 24,
          "probe item is listed in the economy catalog");

    std::vector<cargo_entry> cargo;
    check(cargo_add(cargo, "probe_core", 10), "probes can be added to cargo");
    probe_state state;
    check(probe_cargo_count(cargo) == 10,
          "probe cargo counts the scanner probes in the hold");
    check(probe_can_launch(state, probe_cargo_count(cargo)),
          "probes can launch from a stocked hold");
    check(probe_launch(state, cargo) && state.in_space == 1
              && probe_cargo_count(cargo) == 9,
          "launching a probe moves one from cargo into space");
    check_near(probe_scan_speed_multiplier(state), 1.0f, 1e-5f,
               "one probe leaves scanner speed at baseline");

    for (int i = 1; i < kProbeMaxInSpace; i++) {
        probe_launch(state, cargo);
    }
    check(state.in_space == kProbeMaxInSpace
              && probe_cargo_count(cargo) == 10 - kProbeMaxInSpace,
          "launching fills the per-system probe cap");
    check(!probe_launch(state, cargo) && state.in_space == kProbeMaxInSpace,
          "the probe cap rejects extra launches");
    check_near(probe_scan_speed_multiplier(state), 2.75f, 1e-4f,
               "eight probes accelerate scanning by 2.75x");

    const int recovered = probe_recall(state, cargo);
    check(recovered == kProbeMaxInSpace && state.in_space == 0
              && probe_cargo_count(cargo) == 10,
          "recalling returns every deployed probe to cargo");
    check_near(probe_scan_speed_multiplier(state), 1.0f, 1e-5f,
               "no probes leaves scanner speed at baseline");

    probe_launch(state, cargo);
    probe_lose_all(state);
    check(state.in_space == 0 && probe_cargo_count(cargo) == 9,
          "losing probes clears space without returning them to cargo");

    std::vector<cargo_entry> empty;
    probe_state empty_state;
    check(!probe_can_launch(empty_state, 0) && !probe_launch(empty_state, empty),
          "launching without probes in the hold is rejected");

    const anomaly_def* defs = anomaly_definitions();
    const int count = anomaly_definition_count();
    check(count >= 2, "anomaly catalog defines the cosmic anomalies");
    bool fields_valid = true;
    bool systems_match = true;
    bool unique_sites = true;
    bool unique_from_signals = true;
    for (int i = 0; i < count; i++) {
        const anomaly_def& def = defs[i];
        fields_valid = fields_valid
            && def.id && def.id[0] != '\0'
            && def.name && def.name[0] != '\0'
            && def.system && def.system[0] != '\0';
        const grid_def& grid = grid_def_for(def.site);
        systems_match = systems_match
            && grid.id == def.site
            && TextIsEqual(grid.system, def.system);
        check(anomaly_for_site(def.site) == i,
              "each anomaly site maps back to its definition");
        unique_from_signals = unique_from_signals
            && scan_signal_for_site(def.site) < 0;
        for (int j = i + 1; j < count; j++) {
            unique_sites = unique_sites && defs[j].site != def.site;
        }
    }
    check(fields_valid, "anomaly definitions carry ids, names and systems");
    check(systems_match, "anomaly systems match their site grid definitions");
    check(unique_sites && unique_from_signals,
          "anomaly sites are distinct from each other and from probe signals");

    anomaly_state anomalies;
    anomaly_state_init(anomalies);
    check(int(anomalies.entries.size()) == count,
          "anomaly state starts with one entry per anomaly");
    check(anomaly_can_warp(anomalies, 0)
              && !anomaly_is_completed(anomalies, 0),
          "anomalies can be warped to without scanning");
    int indices[16];
    const int kepler_count =
        anomaly_indices_in_system("KEPLER", indices, 16);
    const int cygnus_count =
        anomaly_indices_in_system("CYGNUS", indices, 16);
    check(kepler_count >= 1 && cygnus_count >= 1
              && anomaly_indices_in_system("UNKNOWN", indices, 16) == 0,
          "anomaly listing filters by system");
    anomaly_complete(anomalies, 0);
    check(anomaly_is_completed(anomalies, 0)
              && !anomaly_can_warp(anomalies, 0),
          "completing an anomaly removes it from warp targets");
    check_near(anomalies.entries[0].respawn_remaining,
               kAnomalyRespawnSeconds, 1e-3f,
               "completing an anomaly starts its respawn timer");
    const Vector3 before = anomaly_anchor_position(
        anomalies, 0, scene_id::fleet);
    const Vector3 star_before = anomaly_star_direction(anomalies, 0);
    check(anomaly_advance(anomalies, kAnomalyRespawnSeconds * 0.5f) == 0
              && anomaly_is_completed(anomalies, 0),
          "anomalies stay cleared until the respawn timer expires");
    check(anomaly_advance(anomalies, kAnomalyRespawnSeconds) == 1u
              && anomaly_can_warp(anomalies, 0)
              && !anomaly_is_completed(anomalies, 0),
          "cleared anomalies respawn after their cooldown");
    const Vector3 after = anomaly_anchor_position(
        anomalies, 0, scene_id::fleet);
    check(Vector3Distance(before, after) > 1.0f,
          "respawned anomalies move to a new system position");
    check(Vector3Distance(star_before,
                          anomaly_star_direction(anomalies, 0)) > 0.01f,
          "respawned anomalies also turn their local star direction");
    const Vector3 to_anomaly = anomaly_direction(anomalies, 0, scene_id::fleet);
    const Vector3 from_anomaly =
        anomaly_site_direction(anomalies, 0, scene_id::fleet);
    check(Vector3Length(Vector3Add(to_anomaly, from_anomaly)) < 0.001f,
          "anomaly directions are symmetric from either end");
    check(!anomaly_can_warp(anomalies, -1)
              && !anomaly_can_warp(anomalies, count),
          "invalid anomaly indices are rejected");

    bool respawns_clear = true;
    for (int ai = 0; ai < count; ai++) {
        const char* system = anomaly_definitions()[ai].system;
        for (int round = 0; round < 12; round++) {
            anomaly_complete(anomalies, ai);
            anomaly_advance(anomalies, kAnomalyRespawnSeconds);
            for (int raw = 0;
                 raw <= static_cast<int>(scene_id::station_interior); raw++) {
                const scene_id observer = static_cast<scene_id>(raw);
                if (observer == scene_id::station_interior
                    || anomaly_for_site(observer) >= 0
                    || !TextIsEqual(grid_def_for(observer).system, system)) {
                    continue;
                }
                const Vector3 to_anomaly =
                    anomaly_direction(anomalies, ai, observer);
                for (int raw_other = 0;
                     raw_other <= static_cast<int>(scene_id::station_interior);
                     raw_other++) {
                    const scene_id other = static_cast<scene_id>(raw_other);
                    if (other == observer
                        || other == scene_id::station_interior
                        || anomaly_for_site(other) >= 0
                        || !TextIsEqual(grid_def_for(other).system, system)) {
                        continue;
                    }
                    const Vector3 to_other = site_direction(observer, other);
                    const float bearing = atan2f(
                        fabsf(to_anomaly.x * to_other.z
                              - to_anomaly.z * to_other.x),
                        to_anomaly.x * to_other.x
                            + to_anomaly.z * to_other.z) * RAD2DEG;
                    if (bearing < 4.0f - 0.01f) {
                        respawns_clear = false;
                    }
                }
            }
        }
    }
    check(respawns_clear,
          "respawned anomalies keep clear of normal site bearings");
}

void test_skills() {
    const skill_def* defs = skill_definitions();
    const int count = skill_definition_count();
    check(count == skill_count && count > 0,
          "skill catalog exposes every skill entry");

    bool fields_valid = true;
    for (int i = 0; i < count; i++) {
        fields_valid = fields_valid
            && defs[i].id && defs[i].id[0] != '\0'
            && defs[i].name && defs[i].name[0] != '\0'
            && defs[i].description && defs[i].description[0] != '\0'
            && defs[i].bonus_per_level != 0.0f
            && defs[i].base_seconds > 0.0f;
    }
    check(fields_valid, "skill definitions carry ids, names and timings");
    check(skill_index_for_id("mining") == skill_mining
              && skill_index_for_id("gunnery") == skill_gunnery
              && skill_index_for_id("astrometrics") == skill_astrometrics
              && skill_index_for_id("mining_drone_operation")
                  == skill_mining_drone_operation
              && skill_index_for_id("missing") == -1,
          "skills are looked up by id");

    skill_state state;
    skill_state_init(state);
    check(int(state.skills.size()) == count,
          "skill state starts with one entry per skill");
    check(skill_active(state) == -1
              && skill_level(state, skill_mining) == 0,
          "skills start at level zero and inactive");

    const skill_bonuses initial = skill_bonuses_for(state);
    check_near(initial.mining_yield_mult, 1.0f, 1e-5f,
               "untrained skills leave mining yield at baseline");
    check_near(initial.weapon_damage_mult, 1.0f, 1e-5f,
               "untrained skills leave weapon damage at baseline");

    check(skill_start_training(state, skill_mining),
          "untrained skill can start training");
    check(skill_active(state) == skill_mining,
          "active training slot tracks the selected skill");
    skill_update(state, 15.0f);
    check(skill_level(state, skill_mining) == 0,
          "half the first level does not grant a level");
    check_near(skill_progress_fraction(state, skill_mining), 0.5f, 0.01f,
               "skill progress reports the elapsed fraction");
    check(skill_update(state, 15.0f),
          "reaching the level duration reports a level up");
    check(skill_level(state, skill_mining) == 1,
          "training advances the skill level");
    check(skill_active(state) == -1,
          "training stops after one level when the queue is empty");
    check_near(skill_progress_fraction(state, skill_mining), 0.0f, 1e-5f,
               "a fresh level starts from zero progress");

    check(skill_start_training(state, skill_gunnery),
          "another skill can start its next level");
    check(skill_active(state) == skill_gunnery,
          "starting training updates the active slot");
    skill_update(state, 30.0f);
    check(skill_level(state, skill_gunnery) == 1
              && skill_active(state) == -1,
          "second level one timing completes the first level");

    check(skill_start_training(state, skill_mining),
          "can start the next level of a trained skill");
    check(skill_level(state, skill_mining) == 1,
          "starting again preserves the previous level");
    skill_update(state, 60.0f);
    check(skill_level(state, skill_mining) == 2
              && skill_active(state) == -1,
          "training level two uses its own duration");
    for (int level = 2; level < kSkillMaxLevel; level++) {
        check(skill_start_training(state, skill_mining),
              "each further level can be started individually");
        const float needed = skill_seconds_to_next(state, skill_mining);
        skill_update(state, needed);
        check(skill_active(state) == -1,
              "finishing a level never rolls into the next one automatically");
    }
    check(skill_level(state, skill_mining) == kSkillMaxLevel,
          "training reaches the maximum level one level at a time");
    check(!skill_start_training(state, skill_mining),
          "maxed skills cannot start training again");
    check(!skill_start_training(state, -1)
              && !skill_start_training(state, count),
          "invalid skill indices are rejected");

    skill_state limited;
    skill_state_init(limited);
    check(!skill_prerequisites_met(limited, skill_drone_interfacing)
              && !skill_can_train(limited, skill_drone_interfacing)
              && !skill_start_training(limited, skill_drone_interfacing)
              && !skill_can_train(limited, skill_mining_drone_operation),
          "drone skills stay locked until the base drones skill is trained");
    check(skill_start_training(limited, skill_drones),
          "the prerequisite-free base skill can start training");
    skill_update(limited, 30.0f);
    check(skill_level(limited, skill_drones) == 1
              && skill_prerequisites_met(limited, skill_drone_interfacing)
              && skill_can_train(limited, skill_drone_interfacing),
          "training the prerequisite unlocks the next skill");
    check(!skill_can_train(limited, skill_medium_drone_operation),
          "medium drone operation requires both drones and light drones");
    limited.skills[skill_drones].level = 2;
    check(!skill_can_train(limited, skill_medium_drone_operation),
          "medium drone operation still requires light drone operation");
    limited.skills[skill_light_drone_operation].level = 1;
    check(skill_can_train(limited, skill_medium_drone_operation)
              && !skill_can_train(limited, skill_heavy_drone_operation),
          "medium drone operation unlocks before heavy drone operation");
    check(skill_can_train(limited, skill_mining_drone_operation),
          "mining drone operation is trainable after unlocking drones");

    skill_state queue_state;
    skill_state_init(queue_state);
    check(skill_queue_add(queue_state, skill_gunnery)
              && skill_active(queue_state) == skill_gunnery
              && skill_queue_size(queue_state) == 0,
          "queuing an idle slot starts training immediately");
    check(skill_next_queued_level(queue_state, skill_gunnery) == 2
              && skill_queue_add(queue_state, skill_gunnery),
          "the active skill can queue its next level");
    check(skill_queue_add(queue_state, skill_mining)
              && skill_queue_add(queue_state, skill_navigation)
              && skill_queue_size(queue_state) == 3,
          "more skills can be appended to the training queue");
    check(skill_queued_levels(queue_state, skill_gunnery) == 1
              && skill_queue_position(queue_state, skill_gunnery) == 1
              && skill_queue_position(queue_state, skill_mining) == 2
              && skill_queue_position(queue_state, skill_navigation) == 3
              && skill_is_queued(queue_state, skill_navigation),
          "queue positions follow insertion order");

    skill_update(queue_state, 30.0f);
    check(skill_level(queue_state, skill_gunnery) == 1
              && skill_active(queue_state) == skill_gunnery
              && skill_queue_size(queue_state) == 2,
          "finishing a level promotes the next queued skill level");
    skill_update(queue_state, 60.0f);
    check(skill_level(queue_state, skill_gunnery) == 2
              && skill_active(queue_state) == skill_mining
              && skill_queue_position(queue_state, skill_navigation) == 1,
          "queued levels advance one level at a time");
    check(skill_queue_remove(queue_state, skill_navigation)
              && skill_queue_size(queue_state) == 0,
          "queued skills can be removed");
    skill_update(queue_state, 30.0f);
    check(skill_level(queue_state, skill_mining) == 1
              && skill_active(queue_state) == -1,
          "training stops once the queue is exhausted");

    skill_state multi_queue;
    skill_state_init(multi_queue);
    skill_start_training(multi_queue, skill_gunnery);
    bool queued_to_max = true;
    for (int level = 2; level <= kSkillMaxLevel; level++) {
        queued_to_max = queued_to_max
            && skill_queue_add(multi_queue, skill_gunnery);
    }
    check(queued_to_max
              && skill_queued_levels(multi_queue, skill_gunnery)
                  == kSkillMaxLevel - 1
              && skill_next_queued_level(multi_queue, skill_gunnery) == 0
              && !skill_queue_add(multi_queue, skill_gunnery),
          "queued levels cannot exceed the skill level cap");

    skill_state full_queue;
    skill_state_init(full_queue);
    skill_start_training(full_queue, skill_gunnery);
    const int queue_fillers[] = {
        skill_mining, skill_capacitor_management, skill_navigation,
        skill_targeting, skill_astrometrics
    };
    bool filled = true;
    for (int i = 0; i < kSkillMaxQueue; i++) {
        filled = filled && skill_queue_add(full_queue, queue_fillers[i]);
    }
    check(filled && skill_queue_size(full_queue) == kSkillMaxQueue
              && !skill_queue_add(full_queue, skill_repair_systems),
          "the training queue enforces its entry cap");

    for (int i = 0; i < count; i++) {
        state.skills[static_cast<size_t>(i)].level = kSkillMaxLevel;
    }
    const skill_bonuses maxed = skill_bonuses_for(state);
    check_near(maxed.mining_yield_mult, 1.25f, 1e-4f,
               "mining skill adds 5% yield per level");
    check_near(maxed.weapon_damage_mult, 1.20f, 1e-4f,
               "gunnery skill adds 4% weapon damage per level");
    check_near(maxed.capacitor_capacity_mult, 1.25f, 1e-4f,
               "capacitor management adds 5% capacity per level");
    check_near(maxed.capacitor_recharge_mult, 1.25f, 1e-4f,
               "capacitor systems operation adds 5% recharge per level");
    check_near(maxed.max_speed_mult, 1.25f, 1e-4f,
               "navigation adds 5% max speed per level");
    check_near(maxed.lock_time_mult, 0.75f, 1e-4f,
               "targeting cuts lock acquisition time by 5% per level");
    check_near(maxed.scan_speed_mult, 1.50f, 1e-4f,
               "astrometrics adds 10% scan speed per level");
    check_near(maxed.repair_mult, 1.25f, 1e-4f,
               "repair systems adds 5% repair amount per level");
    check(maxed.max_active_drones == kSkillMaxLevel,
          "drones skill raises the active drone cap one per level");
    check_near(maxed.drone_damage_mult, 1.50f, 1e-4f,
               "drone interfacing adds 10% drone damage per level");
    check_near(maxed.drone_durability_mult, 1.25f, 1e-4f,
               "drone durability adds 5% drone HP per level");
    check_near(maxed.drone_speed_mult, 1.25f, 1e-4f,
               "drone navigation adds 5% drone speed per level");
    check_near(maxed.drone_control_range_mult, 2.25f, 1e-4f,
               "drone avionics adds 5 km control range per level");
    check_near(maxed.light_drone_damage_mult, 1.25f, 1e-4f,
               "light drone operation adds 5% light drone damage per level");
    check_near(maxed.medium_drone_damage_mult, 1.25f, 1e-4f,
               "medium drone operation adds 5% medium drone damage per level");
    check_near(maxed.heavy_drone_damage_mult, 1.25f, 1e-4f,
               "heavy drone operation adds 5% heavy drone damage per level");
    check_near(maxed.mining_drone_yield_mult, 1.875f, 1e-4f,
               "drone interfacing and mining drone operation scale mining yield");
    check(skill_index_for_id("drones") == skill_drones
              && skill_index_for_id("drone_avionics") == skill_drone_avionics
              && skill_index_for_id("heavy_drone_operation")
                  == skill_heavy_drone_operation,
          "drone skills are looked up by id");

    scan_state scan;
    scan_state_init(scan);
    const signal_def& first = signal_definitions()[0];
    check(scan_start_cycle(scan, 0, first.system),
          "scan cycle starts for the astrometrics speed check");
    scan_update(scan, first.cycle_seconds * 0.5f, first.system, 2.0f);
    check_near(scan_signal_progress(scan, 0),
               1.0f / float(first.cycles_required), 1e-4f,
               "scan speed multiplier shortens a scan cycle");
}

void test_piloting_skills() {
    check(skill_index_for_id("frigate_piloting") == skill_frigate_piloting
              && skill_index_for_id("destroyer_piloting")
                  == skill_destroyer_piloting
              && skill_index_for_id("cruiser_piloting")
                  == skill_cruiser_piloting
              && skill_index_for_id("battlecruiser_piloting")
                  == skill_battlecruiser_piloting
              && skill_index_for_id("battleship_piloting")
                  == skill_battleship_piloting
              && skill_index_for_id("carrier_piloting")
                  == skill_carrier_piloting
              && skill_index_for_id("dreadnought_piloting")
                  == skill_dreadnought_piloting
              && skill_index_for_id("supercarrier_piloting")
                  == skill_supercarrier_piloting
              && skill_index_for_id("titan_piloting")
                  == skill_titan_piloting,
          "all ship piloting skills are registered");
    check(ship_piloting_skill_for_size(ship_size::frigate)
              == skill_frigate_piloting
              && ship_piloting_skill_for_size(ship_size::titan)
                  == skill_titan_piloting
              && ship_piloting_skill_for_size(ship_size::capsule) == -1,
          "ship sizes map to their piloting skills");
    check(skill_series_for(skill_mining) == skill_series::general
              && skill_series_for(skill_drones) == skill_series::drones
              && skill_series_for(skill_mining_drone_operation)
                  == skill_series::drones
              && skill_series_for(skill_frigate_piloting)
                  == skill_series::piloting
              && skill_series_for(skill_titan_piloting)
                  == skill_series::piloting,
          "skills group into general, drone and piloting series");

    const ship_class_def* corvette = find_ship_class("corvette_glb");
    const ship_class_def* capsule = find_ship_class("capsule");
    const ship_class_def* destroyer = find_ship_class("destroyer");
    const ship_class_def* cruiser = find_ship_class("cruiser");
    check(corvette && capsule && destroyer && cruiser,
          "piloting tests find representative ship classes");
    if (!corvette || !capsule || !destroyer || !cruiser) {
        return;
    }

    skill_state state;
    skill_state_init(state);
    check(!ship_class_requires_piloting(*corvette)
              && !ship_class_requires_piloting(*capsule)
              && ship_class_requires_piloting(*destroyer),
          "starter corvette and capsule need no piloting skill");
    check(ship_can_be_piloted(state, *corvette)
              && ship_can_be_piloted(state, *capsule)
              && !ship_can_be_piloted(state, *destroyer),
          "untrained pilots can fly the starter ship but not a destroyer");

    check(skill_can_train(state, skill_frigate_piloting)
              && !skill_can_train(state, skill_destroyer_piloting),
          "destroyer piloting is locked behind frigate piloting");
    state.skills[skill_frigate_piloting].level = 1;
    check(skill_can_train(state, skill_destroyer_piloting)
              && !skill_can_train(state, skill_cruiser_piloting),
          "frigate piloting unlocks destroyers but not cruisers");
    state.skills[skill_destroyer_piloting].level = 1;
    check(ship_can_be_piloted(state, *destroyer),
          "destroyer piloting LV 1 unlocks piloted destroyers");
    check(!ship_can_be_piloted(state, *cruiser)
              && skill_can_train(state, skill_cruiser_piloting),
          "cruiser piloting follows destroyer piloting");
    state.skills[skill_cruiser_piloting].level = 1;
    check(skill_can_train(state, skill_battlecruiser_piloting),
          "battlecruiser piloting follows cruiser piloting");
    state.skills[skill_battlecruiser_piloting].level = 1;
    check(skill_can_train(state, skill_battleship_piloting),
          "battleship piloting follows battlecruiser piloting");
    state.skills[skill_battleship_piloting].level = 1;
    check(skill_can_train(state, skill_carrier_piloting)
              && skill_can_train(state, skill_dreadnought_piloting)
              && !skill_can_train(state, skill_supercarrier_piloting)
              && !skill_can_train(state, skill_titan_piloting),
          "capital piloting branches from battleship piloting");
    state.skills[skill_carrier_piloting].level = 1;
    check(skill_can_train(state, skill_supercarrier_piloting)
              && !skill_can_train(state, skill_titan_piloting),
          "supercarrier piloting follows carrier piloting");
    state.skills[skill_supercarrier_piloting].level = 1;
    check(skill_can_train(state, skill_titan_piloting),
          "titan piloting follows supercarrier piloting");

    skill_state bonus_state;
    skill_state_init(bonus_state);
    skill_bonuses bonuses = skill_bonuses_for(bonus_state);
    apply_piloting_bonuses(bonuses, bonus_state, *destroyer);
    check_near(bonuses.weapon_damage_mult, 1.0f, 1e-4f,
               "untrained piloting skill leaves destroyer damage unchanged");
    bonus_state.skills[skill_destroyer_piloting].level = kSkillMaxLevel;
    bonuses = skill_bonuses_for(bonus_state);
    apply_piloting_bonuses(bonuses, bonus_state, *destroyer);
    check_near(bonuses.weapon_damage_mult, 1.10f, 1e-4f,
               "destroyer piloting adds 2% weapon damage per level");
    bonuses = skill_bonuses_for(bonus_state);
    apply_piloting_bonuses(bonuses, bonus_state, *corvette);
    check_near(bonuses.weapon_damage_mult, 1.0f, 1e-4f,
               "piloting bonuses stay bound to the flown ship class");
    bonus_state.skills[skill_frigate_piloting].level = kSkillMaxLevel;
    bonuses = skill_bonuses_for(bonus_state);
    apply_piloting_bonuses(bonuses, bonus_state, *corvette);
    check_near(bonuses.max_speed_mult, 1.10f, 1e-4f,
               "frigate piloting adds 2% max speed per level");
    check_near(skill_bonuses_for(bonus_state).weapon_damage_mult, 1.0f, 1e-4f,
               "base skill bonuses do not apply piloting bonuses out of context");
}

void test_drones() {
    const drone_def* defs = drone_definitions();
    const int count = drone_definition_count();
    check(count == 4,
          "drone catalog defines three combat roles and a mining drone");
    bool fields_valid = true;
    bool sizes_seen[3] = { false, false, false };
    for (int i = 0; i < count; i++) {
        const drone_def& def = defs[i];
        const bool combat_valid = def.role == drone_role::combat
            && def.damage > 0.0f && def.cooldown > 0.0f;
        const bool mining_valid = def.role == drone_role::mining
            && def.mining_yield > 0.0f
            && def.mining_cycle_seconds > 0.0f;
        fields_valid = fields_valid
            && def.id && def.id[0] != '\0'
            && def.name && def.name[0] != '\0'
            && def.volume > 0.0f && def.bandwidth > 0.0f
            && def.max_speed > 0.0f && def.acceleration > 0.0f
            && def.orbit_radius > 0.0f && def.weapon_range > 0.0f
            && (combat_valid || mining_valid)
            && def.shield > 0.0f && def.armor > 0.0f
            && def.structure > 0.0f && def.shield_regen > 0.0f
            && def.model_path && def.model_path[0] != '\0'
            && def.model_length > 0.0f;
        if (def.size == drone_size::light) sizes_seen[0] = true;
        if (def.size == drone_size::medium) sizes_seen[1] = true;
        if (def.size == drone_size::heavy) sizes_seen[2] = true;
    }
    check(fields_valid, "drone definitions carry complete combat or mining stats");
    check(sizes_seen[0] && sizes_seen[1] && sizes_seen[2],
          "drone catalog covers all three sizes");
    const drone_def* mining = find_drone("mining_drone");
    check(find_drone("light_drone") == &defs[0]
              && find_drone("missing_drone") == nullptr
              && mining && mining->role == drone_role::mining
              && mining->volume == 5.0f && mining->bandwidth == 5.0f
              && mining->mining_yield == 240.0f
              && mining->mining_cycle_seconds == 60.0f,
          "mining drone is looked up by id with laser-equivalent yield");
    check(TextIsEqual(drone_size_label(drone_size::light), "LIGHT")
              && TextIsEqual(drone_size_label(drone_size::heavy), "HEAVY"),
          "drone sizes have readable labels");

    const ship_class_def* capsule = find_ship_class("capsule");
    const ship_class_def* corvette = find_ship_class("corvette_glb");
    const ship_class_def* cruiser = find_ship_class("cruiser");
    check(capsule && capsule->drone_bay == 0.0f
              && capsule->drone_bandwidth == 0.0f,
          "capsules have no drone bay");
    check(corvette && corvette->drone_bay > 0.0f
              && corvette->drone_bandwidth > 0.0f,
          "corvettes carry a small drone bay");
    check(cruiser && cruiser->drone_bay > corvette->drone_bay,
          "larger hulls carry larger drone bays");

    player_fleet fleet;
    int corvette_index = -1;
    for (int i = 0; i < fleet.size(); i++) {
        if (fleet.at(i).class_id == "corvette_glb") {
            corvette_index = i;
            break;
        }
    }
    check(corvette_index >= 0, "starter fleet contains the corvette");
    if (corvette_index >= 0) {
        fleet.set_active(corvette_index);
        const player_ship_state& state = fleet.at(corvette_index);
        check(player_fleet_drone_count(state, "light_drone") == 0
                  && player_fleet_drone_bay_used(state) == 0.0f,
              "ships no longer start with preloaded drones");
        check_near(player_fleet_drone_bay_capacity(state),
                   corvette->drone_bay, 1e-4f,
                   "drone bay capacity comes from the ship class");

        station_storage storage;
        storage.add_cargo(scene_id::station, "light_drone", 3);
        storage.add_cargo(scene_id::station, "mining_drone", 2);
        check(storage.transfer_drones_to_bay(
                  scene_id::station, fleet, "light_drone", 2),
              "station drones load into the ship bay");
        check(player_fleet_drone_count(state, "light_drone") == 2
                  && storage.cargo_count(scene_id::station, "light_drone") == 1
                  && player_fleet_drone_bay_used(state) == 10.0f,
              "loading consumes station stock and fills bay volume");
        check(!storage.transfer_drones_to_bay(
                   scene_id::station, fleet, "light_drone", 1),
              "loading rejects drones that exceed bay volume");
        check(storage.transfer_drones_from_bay(
                  scene_id::station, fleet, "light_drone", 1)
                  && player_fleet_drone_count(state, "light_drone") == 1
                  && storage.cargo_count(scene_id::station, "light_drone") == 2,
              "unloading one drone returns it to station storage");
        check(storage.transfer_drones_to_bay(
                  scene_id::station, fleet, "mining_drone", 1)
                  && player_fleet_drone_count(state, "mining_drone") == 1
                  && player_fleet_drone_bay_used(state) == 10.0f,
              "combat and mining drones share the same bay capacity");
        check(!storage.transfer_drones_from_bay(
                   scene_id::station, fleet, "mining_drone", 2),
              "unloading more drones than the bay holds is rejected");
    }
}

void test_clones() {
    check(implant_definition_count()
              == kImplantSlotCount * kImplantTierCount,
          "implant catalog defines five slots of three tiers each");
    bool slots_complete = true;
    for (int slot = 0; slot < kImplantSlotCount; slot++) {
        int tier_counts[kImplantTierCount] = { 0, 0, 0 };
        for (int i = 0; i < implant_definition_count(); i++) {
            const implant_def& def = implant_definitions()[i];
            if (static_cast<int>(def.slot) != slot) {
                continue;
            }
            if (def.tier < 1 || def.tier > kImplantTierCount) {
                slots_complete = false;
                continue;
            }
            tier_counts[def.tier - 1]++;
            const item_def* item = find_item(def.id);
            if (!item || item->kind != item_kind::implant) {
                slots_complete = false;
            }
        }
        slots_complete = slots_complete && tier_counts[0] == 1
            && tier_counts[1] == 1 && tier_counts[2] == 1;
    }
    check(slots_complete,
          "every slot has three tiered implants listed in the item catalog");
    const implant_def* weapon_1 = find_implant("weapon_implant_1");
    const implant_def* weapon_2 = find_implant("weapon_implant_2");
    const implant_def* weapon_3 = find_implant("weapon_implant_3");
    check(weapon_1 && weapon_2 && weapon_3
              && weapon_1->buy_price < weapon_2->buy_price
              && weapon_2->buy_price < weapon_3->buy_price
              && fabsf(weapon_1->bonus - 0.05f) < 1e-5f
              && fabsf(weapon_2->bonus - 0.10f) < 1e-5f
              && fabsf(weapon_3->bonus - 0.15f) < 1e-5f,
          "implant tiers scale bonus and price together");

    clone_state clone;
    clone_state_init(clone);
    check(clone.home_station == scene_id::station
              && clone_implant_in_slot(clone, implant_slot::weapon) == nullptr
              && clone_implant_in_slot(clone, implant_slot::neural) == nullptr,
          "new games start with a KEPLER medical clone and empty slots");

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "weapon_implant_1", 1);
        storage.add_cargo(scene_id::station, "weapon_implant_2", 1);
        check(!clone_can_install(clone, storage, scene_id::station, "bogus"),
              "unknown implants are rejected");
        check(!clone_can_install(clone, storage, scene_id::station,
                                 "mining_implant_1"),
              "installing needs the implant in station storage");
        check(clone_install(clone, storage, scene_id::station,
                            "weapon_implant_2")
                  && TextIsEqual(
                      clone_implant_in_slot(clone, implant_slot::weapon),
                      "weapon_implant_2")
                  && storage.cargo_count(scene_id::station,
                                         "weapon_implant_2") == 0,
              "installing moves an implant from storage into its slot");
        check(!clone_can_install(clone, storage, scene_id::station,
                                 "weapon_implant_1")
                  && !clone_install(clone, storage, scene_id::station,
                                    "weapon_implant_1")
                  && storage.cargo_count(scene_id::station,
                                         "weapon_implant_1") == 1,
              "an occupied slot rejects a second implant");
        check(clone_remove(clone, storage, scene_id::station,
                           implant_slot::weapon)
                  && clone_implant_in_slot(clone, implant_slot::weapon)
                      == nullptr
                  && storage.cargo_count(scene_id::station,
                                         "weapon_implant_2") == 1,
              "removing an implant returns it to station storage");
        check(!clone_remove(clone, storage, scene_id::station,
                            implant_slot::weapon),
              "removing an empty slot is rejected");
    }

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "weapon_implant_2", 1);
        storage.add_cargo(scene_id::station, "neural_implant_3", 1);
        storage.add_cargo(scene_id::station, "defense_implant_1", 1);
        clone_state fitted;
        clone_state_init(fitted);
        clone_install(fitted, storage, scene_id::station, "weapon_implant_2");
        clone_install(fitted, storage, scene_id::station, "neural_implant_3");
        clone_install(fitted, storage, scene_id::station, "defense_implant_1");
        const implant_bonuses bonuses = implant_bonuses_for(fitted);
        check(fabsf(bonuses.weapon_damage_mult - 1.10f) < 1e-4f
                  && fabsf(bonuses.training_speed_mult - 1.15f) < 1e-4f
                  && fabsf(bonuses.repair_mult - 1.05f) < 1e-4f
                  && fabsf(bonuses.mining_yield_mult - 1.0f) < 1e-4f,
              "installed implants map onto their bonus channels");
        skill_bonuses merged;
        merged.weapon_damage_mult = 1.2f;
        apply_implant_bonuses(fitted, merged);
        check(fabsf(merged.weapon_damage_mult - 1.2f * 1.10f) < 1e-4f
                  && fabsf(merged.training_speed_mult - 1.15f) < 1e-4f,
              "implant bonuses merge multiplicatively with skill bonuses");
        const int stored_before =
            storage.cargo_count(scene_id::station, "neural_implant_3");
        clone_clear_implants(fitted);
        check(clone_implant_in_slot(fitted, implant_slot::weapon) == nullptr
                  && clone_implant_in_slot(fitted, implant_slot::neural)
                      == nullptr
                  && storage.cargo_count(scene_id::station,
                                         "neural_implant_3") == stored_before,
              "destroying implants on death does not return them to storage");
    }

    {
        clone_state moving;
        clone_state_init(moving);
        int aurels = kCloneUpdateCost - 1;
        check(!clone_can_update_home(moving, aurels, scene_id::cygnus_relay)
                  && !clone_update_home(moving, aurels, scene_id::cygnus_relay)
                  && moving.home_station == scene_id::station,
              "updating the clone station needs the full fee");
        aurels = kCloneUpdateCost;
        check(clone_can_update_home(moving, aurels, scene_id::cygnus_relay)
                  && clone_update_home(moving, aurels, scene_id::cygnus_relay)
                  && aurels == 0
                  && moving.home_station == scene_id::cygnus_relay,
              "updating the clone binds the medical clone to the current station");
        check(!clone_can_update_home(moving, 10000, scene_id::cygnus_relay),
              "a clone already at this station needs no update");
        check(!clone_can_update_home(moving, 10000, scene_id::belt),
              "clone stations must be real docking stations");
    }

    {
        station_storage storage;
        storage.add_cargo(scene_id::station, "neural_implant_1", 1);
        clone_state saved;
        clone_state_init(saved);
        saved.home_station = scene_id::cygnus_relay;
        clone_install(saved, storage, scene_id::station, "neural_implant_1");
        clone_state loaded;
        clone_state_init(loaded);
        check(save_decode_clone(save_encode_clone(saved), loaded)
                  && loaded.home_station == scene_id::cygnus_relay
                  && TextIsEqual(
                      clone_implant_in_slot(loaded, implant_slot::neural),
                      "neural_implant_1")
                  && clone_implant_in_slot(loaded, implant_slot::weapon)
                      == nullptr,
              "clone station and implants round-trip through the save chunk");
    }

    {
        market_state market;
        market_state_init(market);
        market_ensure_station(market, scene_id::station);
        const market_quote quote =
            market_quote_for(market, scene_id::station, "weapon_implant_1");
        check(quote.bid_price > 0 && quote.ask_price > quote.bid_price,
              "market makers quote implant items");
    }
}

void test_ship_ai() {
    const ship_ai_profile orbit =
        ship_ai_profile_for(ship_ai_behavior::orbit);
    const ship_ai_profile keep =
        ship_ai_profile_for(ship_ai_behavior::keep_range);
    const ship_ai_profile stationary =
        ship_ai_profile_for(ship_ai_behavior::stationary);
    check(orbit.behavior == ship_ai_behavior::orbit
              && fabsf(orbit.orbit_factor - 0.6f) < 1e-5f
              && fabsf(orbit.keep_range_factor - 0.85f) < 1e-5f,
          "orbit profiles use the 0.6x and 0.85x range factors");
    check(fabsf(ship_ai_engagement_range(orbit, 1000, 15, 15) - 600.0f)
              < 0.01f,
          "orbit engagement range is 60% of the longest weapon range");
    check(fabsf(ship_ai_engagement_range(keep, 1000, 15, 15) - 850.0f)
              < 0.01f,
          "keep-range engagement range is 85% of the longest weapon range");
    check(fabsf(ship_ai_engagement_range(orbit, 10, 100, 100) - 150.0f)
              < 0.01f,
          "engagement range never sits inside the two hulls");
    check(ship_ai_engagement_range(stationary, 1000, 15, 15) == 0.0f
              && ship_ai_engagement_range(orbit, 0, 15, 15) == 0.0f,
          "stationary ships and weaponless ships have no engagement range");

    ship_ai_state state;
    ship_ai_decision decision =
        ship_ai_update(orbit, state, 1000, 15, 15, false, 500);
    check(decision.order == ship_ai_order::none && !state.engaged,
          "no target leaves the AI idle");
    decision = ship_ai_update(orbit, state, 1000, 15, 15, true, 2000);
    check(decision.order == ship_ai_order::approach && !state.engaged
              && fabsf(state.preferred_range - 600.0f) < 0.01f,
          "far targets make the ship approach");
    decision = ship_ai_update(orbit, state, 1000, 15, 15, true, 650);
    check(decision.order == ship_ai_order::orbit && state.engaged,
          "entering the engage band switches to orbit");
    decision = ship_ai_update(orbit, state, 1000, 15, 15, true, 700);
    check(decision.order == ship_ai_order::orbit && state.engaged,
          "hysteresis keeps orbiting inside the disengage band");
    decision = ship_ai_update(orbit, state, 1000, 15, 15, true, 900);
    check(decision.order == ship_ai_order::approach && !state.engaged,
          "leaving the disengage band falls back to approach");

    ship_ai_state keep_state;
    decision = ship_ai_update(keep, keep_state, 1000, 15, 15, true, 500);
    check(decision.order == ship_ai_order::keep_range && keep_state.engaged
              && fabsf(decision.range - 850.0f) < 0.01f,
          "keep-range profiles hold their preferred distance");
    ship_ai_state stationary_state;
    decision = ship_ai_update(stationary, stationary_state, 1000, 15, 15,
                              true, 100);
    check(decision.order == ship_ai_order::none
              && !stationary_state.engaged,
          "stationary profiles never move");
}

void test_save_system() {
    save_writer writer;
    writer.u8(0x12);
    writer.u16(0x3456);
    writer.u32(0x789abcdeu);
    writer.u64(0x0102030405060708ull);
    writer.i32(-7);
    writer.i64(-9);
    writer.f32(2.5f);
    writer.boolean(true);
    writer.text("hello");
    writer.raw("ab", 2);
    save_reader reader(writer.data());
    check(reader.u8() == 0x12 && reader.u16() == 0x3456
              && reader.u32() == 0x789abcdeu
              && reader.u64() == 0x0102030405060708ull,
          "save reader decodes little-endian integers");
    const int32_t signed32 = reader.i32();
    const int64_t signed64 = reader.i64();
    const float float_value = reader.f32();
    const bool bool_value = reader.boolean();
    const std::string text_value = reader.text();
    check(signed32 == -7 && signed64 == -9 && bool_value
              && text_value == "hello",
          "save reader decodes signed, boolean and text values");
    check_near(float_value, 2.5f, 1e-6f, "save reader decodes floats");
    check(reader.ok(), "save reader reports a clean cursor");

    save_file file;
    file.saved_at = 1234567890ull;
    save_writer chunk_writer;
    chunk_writer.u32(42);
    chunk_writer.text("payload");
    save_chunk chunk;
    chunk.id = 7;
    chunk.payload = chunk_writer.data();
    file.chunks.push_back(chunk);
    save_chunk future;
    future.id = 999;
    future.payload = { 1, 2, 3 };
    file.chunks.push_back(future);

    std::vector<uint8_t> bytes;
    check(save_encode(file, bytes, true), "save file encodes with compression");
    save_file decoded;
    check(save_decode(bytes, decoded) && decoded.saved_at == 1234567890ull
              && decoded.chunks.size() == 2
              && save_find_chunk(decoded, 7) != nullptr
              && save_find_chunk(decoded, 999) != nullptr,
          "compressed save file round-trips chunks including unknown ids");
    std::vector<uint8_t> uncompressed;
    save_file decoded_raw;
    check(save_encode(file, uncompressed, false)
              && save_decode(uncompressed, decoded_raw)
              && decoded_raw.chunks.size() == 2,
          "uncompressed save file round-trips chunks");

    save_file rejected;
    std::vector<uint8_t> corrupt = bytes;
    corrupt[0] = 'X';
    check(!save_decode(corrupt, rejected), "corrupt save magic is rejected");
    std::vector<uint8_t> truncated = bytes;
    truncated.resize(truncated.size() / 2);
    check(!save_decode(truncated, rejected), "truncated saves are rejected");

    save_meta meta;
    meta.scene = static_cast<uint16_t>(scene_id::station);
    meta.docked = false;
    meta.dock_origin_scene = static_cast<uint16_t>(scene_id::station);
    meta.dock_origin_region = "VERGE";
    meta.dock_origin_system = "KEPLER";
    meta.active_ship = 2;
    meta.aurels = 777;
    meta.has_ship_pose = true;
    meta.ship_x = 1.5f;
    meta.ship_y = -2.5f;
    meta.ship_z = 3.5f;
    meta.ship_yaw_deg = 90.0f;
    meta.has_camera_orbit = true;
    meta.camera_distance = 42.0f;
    meta.camera_yaw = 1.25f;
    meta.camera_pitch = -0.4f;
    save_meta decoded_meta;
    check(save_decode_meta(save_encode_meta(meta), decoded_meta)
              && decoded_meta.scene == meta.scene
              && !decoded_meta.docked
              && decoded_meta.active_ship == 2
              && decoded_meta.aurels == 777
              && decoded_meta.has_ship_pose
              && TextIsEqual(decoded_meta.dock_origin_system.c_str(),
                             "KEPLER"),
          "save meta round-trips location and ship pose");
    check(std::fabs(decoded_meta.ship_x - 1.5f) < 1e-5f
              && std::fabs(decoded_meta.ship_y + 2.5f) < 1e-5f
              && std::fabs(decoded_meta.ship_z - 3.5f) < 1e-5f
              && std::fabs(decoded_meta.ship_yaw_deg - 90.0f) < 1e-4f,
          "save meta round-trips ship coordinates and yaw");
    check(decoded_meta.has_camera_orbit
              && std::fabs(decoded_meta.camera_distance - 42.0f) < 1e-4f
              && std::fabs(decoded_meta.camera_yaw - 1.25f) < 1e-5f
              && std::fabs(decoded_meta.camera_pitch + 0.4f) < 1e-5f,
          "save meta round-trips the camera orbit");

    save_writer legacy_meta;
    legacy_meta.u16(static_cast<uint16_t>(scene_id::station));
    legacy_meta.boolean(true);
    legacy_meta.u16(static_cast<uint16_t>(scene_id::station));
    legacy_meta.text("VERGE");
    legacy_meta.text("KEPLER");
    legacy_meta.u32(0);
    legacy_meta.i32(100);
    save_chunk legacy_chunk;
    legacy_chunk.id = static_cast<uint16_t>(save_chunk_id::meta);
    legacy_chunk.payload = legacy_meta.data();
    save_meta legacy_decoded;
    check(save_decode_meta(legacy_chunk, legacy_decoded)
              && !legacy_decoded.has_ship_pose
              && legacy_decoded.aurels == 100,
          "meta chunks written before the ship pose fields still load");

    player_fleet fleet;
    int corvette_index = -1;
    for (int i = 0; i < fleet.size(); i++) {
        if (fleet.at(i).class_id == "corvette_glb") {
            corvette_index = i;
            break;
        }
    }
    if (corvette_index >= 0) {
        fleet.set_active(corvette_index);
    }
    player_ship_state& ship = fleet.active();
    cargo_add(ship.cargo, "probe_core", 5);
    player_fleet_fit_weapon(ship, 0, "pulse_laser_s");
    ship.has_runtime = true;
    ship.runtime.capacitor = 123.0f;
    ship.runtime.health.shield = 45.0f;
    if (fleet.size() > 1) {
        fleet.at(1).station = scene_id::cygnus_relay;
    }
    player_fleet loaded_fleet;
    const save_chunk fleet_chunk = save_encode_fleet(fleet);
    check(save_decode_fleet(fleet_chunk, loaded_fleet)
              && loaded_fleet.size() == fleet.size()
              && loaded_fleet.active_index() == fleet.active_index()
              && player_fleet_cargo_count(loaded_fleet.active(), "probe_core")
                  == 5
              && loaded_fleet.active().weapons.size() == ship.weapons.size()
              && loaded_fleet.active().weapons[0] == "pulse_laser_s"
              && loaded_fleet.active().has_runtime,
          "fleet round-trips ships, cargo, weapons and runtime");
    check_near(loaded_fleet.active().runtime.capacitor, 123.0f, 1e-5f,
               "fleet runtime capacitor survives a round-trip");
    check(loaded_fleet.at(0).station == fleet.at(0).station
              && (fleet.size() <= 1
                  || loaded_fleet.at(1).station == scene_id::cygnus_relay),
          "fleet round-trips each ship's parked station");
    save_chunk legacy_fleet_chunk = fleet_chunk;
    legacy_fleet_chunk.payload.resize(
        legacy_fleet_chunk.payload.size() - 4 - 2 * fleet.size());
    player_fleet legacy_fleet;
    check(save_decode_fleet(legacy_fleet_chunk, legacy_fleet)
              && legacy_fleet.size() == fleet.size()
              && legacy_fleet.at(0).station == scene_id::station
              && (fleet.size() <= 1
                  || legacy_fleet.at(1).station == scene_id::station),
          "fleet saves without a station table default to Kepler");
    player_fleet shipless = fleet;
    shipless.clear_active();
    player_fleet loaded_shipless;
    check(save_decode_fleet(save_encode_fleet(shipless), loaded_shipless)
              && loaded_shipless.size() == shipless.size()
              && !loaded_shipless.has_active(),
          "fleet round-trips a cleared active ship");

    station_storage storage;
    storage.add_cargo(scene_id::station, "iron_ore", 12);
    storage.add_cargo(scene_id::cygnus_relay, "probe_core", 4);
    station_storage loaded_storage;
    check(save_decode_storage(save_encode_storage(storage), loaded_storage)
              && loaded_storage.cargo_count(scene_id::station, "iron_ore")
                  == 12
              && loaded_storage.cargo_count(scene_id::cygnus_relay, "probe_core")
                  == 4,
          "station storage round-trips every station bin");

    skill_state skills;
    skill_state_init(skills);
    skill_start_training(skills, skill_mining);
    skill_update(skills, 15.0f);
    skill_queue_add(skills, skill_gunnery);
    skill_queue_add(skills, skill_navigation);
    skill_state loaded_skills;
    skill_state_init(loaded_skills);
    check(save_decode_skills(save_encode_skills(skills), loaded_skills)
              && skill_active(loaded_skills) == skill_mining
              && skill_level(loaded_skills, skill_mining) == 0,
          "skills round-trip the active training slot");
    check(skill_queue_size(loaded_skills) == 2
              && skill_queue_position(loaded_skills, skill_gunnery) == 1
              && skill_queue_position(loaded_skills, skill_navigation) == 2,
          "skills round-trip the training queue order");
    check_near(skill_progress_fraction(loaded_skills, skill_mining), 0.5f,
               0.01f, "skill progress survives a save round-trip");

    mission_state missions;
    mission_state_init(missions);
    reputation_state mission_rep;
    reputation_state_init(mission_rep);
    check(mission_accept(missions, 0, mission_rep),
          "a mission starts for the save round-trip");
    mission_state loaded_missions;
    mission_state_init(loaded_missions);
    check(save_decode_missions(save_encode_missions(missions),
                               loaded_missions)
              && mission_status_for(loaded_missions, 0, storage)
                  == mission_status_for(missions, 0, storage),
          "missions round-trip their status");

    const blueprint_recipe* recipe = blueprint_recipes();
    manufacturing_state manufacturing;
    if (recipe) {
        manufacturing.job.active = true;
        manufacturing.job.station = scene_id::station;
        manufacturing.job.blueprint_id = recipe->blueprint_id;
        manufacturing.job.output_id = recipe->output_id;
        manufacturing.job.output_count = recipe->output_count;
        manufacturing.job.elapsed = 2.0f;
        manufacturing.job.duration = recipe->seconds;
    }
    manufacturing_state loaded_mfg;
    check(recipe && save_decode_manufacturing(
                        save_encode_manufacturing(manufacturing), loaded_mfg)
              && loaded_mfg.job.active
              && TextIsEqual(loaded_mfg.job.blueprint_id,
                             recipe->blueprint_id)
              && TextIsEqual(loaded_mfg.job.output_id, recipe->output_id)
              && loaded_mfg.job.station == scene_id::station,
          "manufacturing job round-trips with recipe lookup");
    check_near(loaded_mfg.job.elapsed, 2.0f, 1e-4f,
               "manufacturing elapsed time survives a round-trip");

    scan_state scan;
    scan_state_init(scan);
    scan.signals[0].scan_progress = 0.5f;
    scan.signals[0].resolved = true;
    scan.signals[1].completed = true;
    scan.active_signal = 0;
    scan.cycle_elapsed = 4.0f;
    anomaly_state anomalies;
    anomaly_state_init(anomalies, 77u);
    anomaly_complete(anomalies, 0);
    anomalies.entries[0].bearing_offset = 0.5f;
    anomalies.entries[0].radius_scale = 1.1f;
    scan_state loaded_scan;
    scan_state_init(loaded_scan);
    anomaly_state loaded_anomalies;
    anomaly_state_init(loaded_anomalies);
    check(save_decode_exploration(
              save_encode_exploration(scan, anomalies), loaded_scan,
              loaded_anomalies)
              && scan_signal_state(loaded_scan, 0) == signal_state::resolved
              && scan_signal_state(loaded_scan, 1) == signal_state::completed
              && !anomaly_can_warp(loaded_anomalies, 0)
              && scan_active_signal(loaded_scan) == -1
              && loaded_anomalies.spawn_seed == 77u
              && loaded_anomalies.entries[0].respawn_remaining
                  == anomalies.entries[0].respawn_remaining
              && loaded_anomalies.entries[0].bearing_offset == 0.5f
              && loaded_anomalies.entries[0].radius_scale == 1.1f,
          "exploration round-trips signals and anomaly completion");

    site_state_store sites;
    site_state& belt = sites.for_site(scene_id::belt);
    asteroid_field_state field;
    field.changes.push_back(asteroid_rock_state { 4, 10 });
    field.changes.push_back(asteroid_rock_state { 5, 0, 120.0f });
    belt.asteroid_fields.push_back(field);
    ship_runtime_state runtime;
    runtime.health.shield = 12.0f;
    runtime.capacitor = 50.0f;
    weapon_runtime_state weapon_state;
    weapon_state.heat = 0.25f;
    weapon_state.online = false;
    runtime.weapons.push_back(weapon_state);
    belt.ships.push_back(runtime);
    wreck_state wreck;
    wreck.class_id = "corvette_glb";
    wreck.position = { 1.0f, 2.0f, 3.0f };
    wreck.yaw_deg = 45.0f;
    wreck.cargo.push_back(cargo_entry { "iron_ore", 3 });
    belt.wrecks.push_back(wreck);
    belt.containers_looted = { false, true };
    site_state_store loaded_sites;
    const bool sites_ok = save_decode_site_states(
        save_encode_site_states(sites), loaded_sites);
    const site_state* loaded_belt = loaded_sites.find(scene_id::belt);
    check(sites_ok && loaded_belt
              && loaded_belt->asteroid_fields.size() == 1
              && loaded_belt->asteroid_fields[0].changes.size() == 2
              && loaded_belt->asteroid_fields[0].changes[0].index == 4
              && loaded_belt->asteroid_fields[0].changes[0].reserve == 10
              && loaded_belt->asteroid_fields[0].changes[0].respawn_remaining
                  == -1.0f
              && loaded_belt->asteroid_fields[0].changes[1].index == 5
              && loaded_belt->asteroid_fields[0].changes[1].reserve == 0
              && loaded_belt->asteroid_fields[0].changes[1].respawn_remaining
                  == 120.0f,
          "site states round-trip sparse asteroid changes and respawn timers");
    if (loaded_belt && loaded_belt->asteroid_fields.size() == 1
        && loaded_belt->asteroid_fields[0].changes.size() == 2) {
        save_apply_offline_sites(loaded_sites, 100);
        check_near(
            loaded_belt->asteroid_fields[0].changes[1].respawn_remaining,
            20.0f, 1e-4f,
            "offline progress advances stored asteroid respawn timers");
        save_apply_offline_sites(loaded_sites, 30);
        check(loaded_belt->asteroid_fields[0].changes[1].respawn_remaining
                  == 0.0f,
              "expired offline respawn timers clamp to zero");
    }
    check(loaded_belt && loaded_belt->ships.size() == 1
              && loaded_belt->ships[0].weapons.size() == 1
              && !loaded_belt->ships[0].weapons[0].online
              && loaded_belt->wrecks.size() == 1
              && loaded_belt->wrecks[0].cargo.size() == 1
              && loaded_belt->containers_looted.size() == 2
              && loaded_belt->containers_looted[1],
          "site states round-trip ships, wrecks and looted containers");

    skill_state off_skills;
    skill_state_init(off_skills);
    skill_start_training(off_skills, skill_mining);
    for (int level = 2; level <= kSkillMaxLevel; level++) {
        skill_queue_add(off_skills, skill_mining);
    }
    skill_queue_add(off_skills, skill_gunnery);
    manufacturing_state off_mfg;
    off_mfg.job.active = true;
    off_mfg.job.station = scene_id::station;
    if (recipe) {
        off_mfg.job.blueprint_id = recipe->blueprint_id;
        off_mfg.job.output_id = recipe->output_id;
        off_mfg.job.output_count = recipe->output_count;
    }
    off_mfg.job.duration = 10.0f;
    save_apply_offline(off_skills, off_mfg, 30);
    check(skill_level(off_skills, skill_mining) == 1,
          "offline progress finishes skill levels");
    save_apply_offline(off_skills, off_mfg, 420);
    check(skill_level(off_skills, skill_mining) == kSkillMaxLevel
              && skill_active(off_skills) == skill_gunnery,
          "offline progress promotes the next queued skill");
    check(manufacturing_ready(off_mfg, scene_id::station),
          "offline progress advances manufacturing to ready");

    reputation_state save_rep;
    reputation_state_init(save_rep);
    reputation_add(save_rep, faction_id::verge, 15);
    reputation_add(save_rep, faction_id::cygnus, -20);
    reputation_state loaded_rep;
    reputation_state_init(loaded_rep);
    check(save_decode_reputation(save_encode_reputation(save_rep),
                                 loaded_rep)
              && reputation_standing(loaded_rep, faction_id::verge) == 15
              && reputation_standing(loaded_rep, faction_id::cygnus) == -20
              && reputation_standing(loaded_rep, faction_id::marauders) == 0,
          "faction standings round-trip through the save chunk");

    market_state market;
    market_state_init(market);
    market_ensure_station(market, scene_id::station);
    station_storage market_storage;
    int market_aurels = 5000;
    check(market_trade_now(market, market_storage, market_aurels,
                           scene_id::station, "iron_ore", order_side::buy, 1,
                           save_rep),
          "save fixture buys one item for trade history");
    const market_quote resting_quote =
        market_quote_for(market, scene_id::station, "iron_ore");
    const int resting_price = std::max(1, resting_quote.bid_price - 5);
    market_place_order(market, market_storage, market_aurels,
                       scene_id::station, "iron_ore", order_side::buy,
                       resting_price, 5, save_rep);
    market_state loaded_market;
    market_state_init(loaded_market);
    check(save_decode_market(save_encode_market(market), loaded_market)
              && loaded_market.seeded_stations.size() == 1
              && loaded_market.seeded_stations[0] == scene_id::station
              && loaded_market.orders.size() == market.orders.size()
              && market_player_orders(loaded_market, scene_id::station).size()
                  == 1
              && market_player_orders(loaded_market, scene_id::station)[0]
                         ->price == resting_price
              && loaded_market.history.size() == 1
              && loaded_market.history[0].item_id == "iron_ore"
              && loaded_market.history[0].side == order_side::buy
              && loaded_market.history[0].quantity == 1,
          "market quotes, seeded stations and player orders round-trip");

    contract_state contracts;
    contract_state_init(contracts);
    contract_accept(contracts, market_storage, market_aurels, save_rep,
                    scene_id::station, 0);
    contract_state loaded_contracts;
    contract_state_init(loaded_contracts);
    check(save_decode_contracts(save_encode_contracts(contracts),
                                loaded_contracts)
              && contract_entry_for(loaded_contracts, 0).status
                  == contract_status::completed
              && contract_entry_for(loaded_contracts, 0).remaining > 0.0f,
          "contract statuses and timers round-trip");

    const std::string save_path = save_file_path("codec_test.sav");
    save_remove_file(save_path);
    std::vector<uint8_t> written;
    save_encode(file, written, false);
    std::vector<uint8_t> readback;
    check(save_write_file(save_path, written)
              && save_read_file(save_path, readback)
              && readback == written,
          "save files write and read back through the save directory");
    std::vector<uint8_t> second;
    save_file newer = file;
    newer.saved_at = 999ull;
    save_encode(newer, second, false);
    std::vector<uint8_t> backup;
    check(save_write_file(save_path, second)
              && save_read_file(save_path + ".bak", backup)
              && backup == written,
          "atomic save keeps the previous file as .bak");
    check(save_remove_file(save_path),
          "save files and their backup can be removed");
    std::error_code ec;
    check(!std::filesystem::exists(save_path, ec)
              && !std::filesystem::exists(save_path + ".bak", ec),
          "removing a save clears its backup");
}

void test_save_slots() {
    for (int i = 0; i < kSaveSlotCount; i++) {
        save_delete_slot(i);
    }
    const std::vector<save_slot_info> empty_slots = save_list_slots();
    check(empty_slots.size() == static_cast<size_t>(kSaveSlotCount)
              && !empty_slots[0].exists && !empty_slots[5].exists,
          "six empty save slots are listed by default");

    save_meta meta;
    meta.scene = static_cast<uint16_t>(scene_id::station);
    meta.docked = true;
    meta.dock_origin_scene = static_cast<uint16_t>(scene_id::station);
    meta.dock_origin_region = "VERGE";
    meta.dock_origin_system = "KEPLER";
    meta.active_ship = 0;
    meta.aurels = 1234;
    meta.slot_name = "ALPHA";
    meta.ship_class = "corvette_glb";
    player_fleet fleet;
    save_file fixture;
    fixture.saved_at = 1700000000ull;
    fixture.chunks.push_back(save_encode_meta(meta));
    fixture.chunks.push_back(save_encode_fleet(fleet));
    std::vector<uint8_t> bytes;
    check(save_encode(fixture, bytes),
          "slot fixture encodes to a save file");
    check(save_write_file(save_slot_path(1), bytes),
          "slot fixture writes to slot 2");

    std::vector<save_slot_info> slots = save_list_slots();
    check(slots[1].exists && slots[1].valid && !slots[1].corrupt
              && slots[1].name == "ALPHA"
              && slots[1].aurels == 1234
              && slots[1].ship_class == "corvette_glb"
              && slots[1].system == "KEPLER"
              && slots[1].site == "STATION"
              && slots[1].saved_at == 1700000000ull,
          "slot summary reports time, location, ship class and aurels");

    check(save_rename_slot(1, "BETA"), "a save slot can be renamed");
    slots = save_list_slots();
    save_file renamed;
    check(slots[1].valid && slots[1].name == "BETA"
              && save_read_slot_file(1, renamed)
              && save_find_chunk(renamed, static_cast<uint16_t>(
                     save_chunk_id::fleet)) != nullptr,
          "renaming preserves the other save chunks");

    save_meta legacy_meta = meta;
    legacy_meta.ship_class.clear();
    legacy_meta.slot_name.clear();
    save_file legacy;
    legacy.saved_at = 1700000001ull;
    legacy.chunks.push_back(save_encode_meta(legacy_meta));
    legacy.chunks.push_back(save_encode_fleet(fleet));
    std::vector<uint8_t> legacy_bytes;
    check(save_encode(legacy, legacy_bytes)
              && save_write_file(save_slot_path(4), legacy_bytes),
          "legacy-style slot fixture writes");
    slots = save_list_slots();
    check(slots[4].valid && slots[4].ship_class == "corvette_glb",
          "old saves recover the ship class from the fleet chunk");

    check(save_write_file(save_slot_path(2), { 1, 2, 3 }),
          "corrupt slot fixture writes");
    check(save_write_file(save_slot_path(3), bytes)
              && save_write_file(save_slot_path(3), { 1, 2, 3 }),
          "backup fallback fixture writes a bad main with a valid backup");
    slots = save_list_slots();
    check(slots[2].exists && slots[2].corrupt && !slots[2].valid,
          "a broken slot is reported as corrupt");
    check(slots[3].valid && slots[3].from_backup,
          "a broken main save falls back to its backup");

    check(save_delete_slot(1), "slot deletion succeeds");
    std::error_code ec;
    check(save_delete_slot(1)
              && !std::filesystem::exists(save_slot_path(1), ec)
              && !std::filesystem::exists(save_slot_path(1) + ".bak", ec),
          "deleting a slot removes its save and backup");

    for (int i = 0; i < kSaveSlotCount; i++) {
        save_delete_slot(i);
    }
    slots = save_list_slots();
    check(slots.size() == static_cast<size_t>(kSaveSlotCount)
              && !slots[1].exists && !slots[2].exists
              && !slots[3].exists && !slots[4].exists,
          "slot test fixtures are cleaned up");
}

void test_station_repair() {
    player_ship_state ship;
    ship.class_id = "corvette_glb";
    const ship_class_def* cls = find_ship_class("corvette_glb");
    check(cls != nullptr, "corvette class exists for repair quotes");
    if (!cls) {
        return;
    }
    ship.has_runtime = true;
    ship.runtime.health = cls->durability;
    check(!station_repair_quote_for(
              ship, cls->durability, cls->durability, 1.5f).has_damage(),
          "undamaged ship needs no repair");
    check(station_repair_cost(0.0f) == 0,
          "no missing hit points cost nothing");

    ship.runtime.health.shield = 100.0f;
    ship.runtime.health.armor = 300.0f;
    const float mult = 1.5f;
    check(player_fleet_add_drone(ship, "light_drone")
              && player_fleet_add_drone(ship, "mining_drone"),
          "drones fit in the corvette bay for repair");
    for (player_drone_state& drone : ship.drones) {
        const drone_def* def = find_drone(drone.drone_id.c_str());
        if (def) {
            drone.health = drone_full_health(*def, mult);
        }
        drone.health.armor = 0.0f;
    }
    const station_repair_quote quote = station_repair_quote_for(
        ship, ship.runtime.health, cls->durability, mult);
    check_near(quote.ship_missing,
               (cls->durability.shield - 100.0f)
                   + (cls->durability.armor - 300.0f),
               0.01f, "quote counts missing shield and armor");
    check(quote.drone_count == 2 && quote.damaged_drones == 2,
          "quote counts every damaged bay drone");
    check_near(quote.drone_missing,
               (80.0f + 70.0f) * mult, 0.01f,
               "drone missing hit points use the durability maximum");
    check(quote.cost == 123,
          "repair cost is 0.1 Aurel per missing hit point rounded up");

    station_repair_apply(ship, cls->durability, mult);
    check_near(ship.runtime.health.shield, cls->durability.shield, 0.01f,
               "repair restores the ship shield layer");
    check_near(ship.runtime.health.armor, cls->durability.armor, 0.01f,
               "repair restores the ship armor layer");
    check_near(ship.runtime.health.structure, cls->durability.structure,
               0.01f, "repair restores the ship structure layer");
    const drone_def* light = find_drone("light_drone");
    const drone_def* mining = find_drone("mining_drone");
    if (light && mining) {
        for (const player_drone_state& drone : ship.drones) {
            const drone_def* def =
                drone.drone_id == light->id ? light : mining;
            check_near(drone.health.shield, def->shield * mult, 0.01f,
                       "repair fills drone shields to the scaled maximum");
            check_near(drone.health.armor, def->armor * mult, 0.01f,
                       "repair fills drone armor to the scaled maximum");
            check_near(drone.health.structure, def->structure * mult,
                       0.01f,
                       "repair fills drone structure to the scaled maximum");
        }
    }
    check(!station_repair_quote_for(
              ship, ship.runtime.health, cls->durability, mult).has_damage(),
          "a repaired ship and bay need no further repair");

    market_state market;
    market_state_init(market);
    market_record_repair(market, scene_id::station, "Corvette", 123);
    check(market.history.size() == 1
              && market.history[0].kind == market_trade_kind::repair
              && market.history[0].item_id == "Corvette"
              && market.history[0].price == 123
              && market.history[0].quantity == 1,
          "repair bills are recorded in the trade history");
    market_state loaded;
    market_state_init(loaded);
    check(save_decode_market(save_encode_market(market), loaded)
              && loaded.history.size() == 1
              && loaded.history[0].kind == market_trade_kind::repair
              && loaded.history[0].item_id == "Corvette"
              && loaded.history[0].price == 123,
          "repair bills round-trip through the market save chunk");
}

void run_core_tests() {
    test_game_config();
    test_config_persistence();
    test_scene_rebase();
    test_screen_projection();
    test_camera_zoom();
    test_player_fleet();
    test_player_fleet_fitting();
    test_player_fleet_cargo();
    test_wreck_loot();
    test_station_storage();
    test_station_repair();
    test_economy();
    test_reputation();
    test_contracts();
    test_missions();
    test_exploration();
    test_probes_and_anomalies();
    test_skills();
    test_piloting_skills();
    test_drones();
    test_clones();
    test_ship_ai();
    test_save_system();
    test_save_slots();
}
