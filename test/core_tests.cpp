#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "test_check.hpp"

#include "camera.hpp"
#include "combat/weapon_def.hpp"
#include "scenes/scene_rebase.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "utils/game_config.hpp"
#include "utils/screen_projection.hpp"

namespace {

void test_game_config() {
    game_config& config = game_config::singleton();
    const bool old_exit = config.get_should_exit();
    const bool old_grid = config.get_enable_grid_draw();
    const bool old_debug = config.get_enable_debug_hud();
    const bool old_targets = config.get_enable_target_list();
    const bool old_bloom = config.get_enable_bloom();
    const bool old_fxaa = config.get_enable_fxaa();
    const int old_fps = config.get_max_fps();
    const int old_quality = config.get_black_hole_quality();

    check(!config.get_should_exit(), "default config does not exit");
    check(!config.get_enable_grid_draw(), "default config hides the grid");
    check(!config.get_enable_debug_hud(), "default config hides debug hud");
    check(!config.get_enable_target_list(), "default config hides target list");
    check(config.get_enable_bloom(), "default config enables bloom");
    check(config.get_enable_fxaa(), "default config enables fxaa");
    check(config.get_max_fps() == 80, "default config targets 80 fps");
    check(config.get_black_hole_quality() == 4,
          "default black hole quality is the high setting");

    config.set_should_exit(true);
    check(config.get_should_exit(), "should_exit setter stores its flag");
    config.set_enable_grid_draw(true);
    check(config.get_enable_grid_draw(), "grid setter stores its flag");
    config.set_enable_debug_hud(true);
    check(config.get_enable_debug_hud(), "debug hud setter stores its flag");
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

    config.set_should_exit(old_exit);
    config.set_enable_grid_draw(old_grid);
    config.set_enable_debug_hud(old_debug);
    config.set_enable_target_list(old_targets);
    config.set_enable_bloom(old_bloom);
    config.set_enable_fxaa(old_fxaa);
    config.set_max_fps(old_fps);
    config.set_black_hole_quality(old_quality);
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

}

void test_player_fleet() {
    player_fleet fleet;
    check(fleet.size() == ship_class_catalog_size(),
          "player fleet starts with one ship per catalog class");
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

    check(!fleet.set_active(-1), "negative active index is rejected");
    check(!fleet.set_active(fleet.size()), "out of range active index is rejected");
    check(fleet.set_active(1), "valid active index switches ships");
    check(fleet.active_index() == 1, "active index reflects the switch");
    check(fleet.active().class_id == fleet.at(1).class_id,
          "active ship follows the selected entry");

    fleet.at(0).weapons = { "autocannon_s" };
    check(fleet.at(1).weapons.empty() && fleet.at(0).weapons.size() == 1,
          "hangar entries keep independent loadouts");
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

void run_core_tests() {
    test_game_config();
    test_scene_rebase();
    test_screen_projection();
    test_player_fleet();
    test_player_fleet_fitting();
}
