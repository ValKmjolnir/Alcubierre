#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "test_check.hpp"

#include "combat/warp_driver.hpp"
#include "combat/warp_timing.hpp"
#include "rendering/mesh_renderer.hpp"
#include "rendering/warp.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ship/warp_in_ship.hpp"

namespace {

constexpr float kStep = 1.0f / 60.0f;

struct null_renderer: mesh_renderer {
    void draw_lit_mesh(const Mesh&, const Matrix&, const lit_surface&) override {}
};

void test_warp_timing() {
    using namespace warp_timing;

    check_near(speed_shape(0.0f), 0.0f, 1e-6f,
               "warp speed starts at zero");
    check_near(speed_shape(kSpoolSeconds), 0.0f, 1e-6f,
               "warp speed ends at zero");
    check_near(speed_shape(kAccelSeconds * 0.5f), 0.5f, 1e-4f,
               "warp acceleration is half speed at its midpoint");
    check_near(
        speed_shape(kAccelSeconds + kCruiseSeconds * 0.5f), 1.0f, 1e-6f,
        "warp cruise holds full speed");

    bool shape_symmetric = true;
    for (int i = 1; i < 20; i++) {
        const float t = kSpoolSeconds * float(i) / 20.0f;
        shape_symmetric = shape_symmetric
            && std::fabs(speed_shape(t) - speed_shape(kSpoolSeconds - t))
                < 1e-4f;
    }
    check(shape_symmetric, "warp speed envelope is symmetric in time");

    bool accel_monotonic = true;
    bool decel_monotonic = true;
    float previous = speed_shape(0.0f);
    for (int i = 1; i <= 10; i++) {
        const float current =
            speed_shape(kAccelSeconds * float(i) / 10.0f);
        accel_monotonic = accel_monotonic && current >= previous - 1e-5f;
        previous = current;
    }
    previous = 1.0f;
    for (int i = 1; i <= 10; i++) {
        const float t = kAccelSeconds + kCruiseSeconds
            + kDecelSeconds * float(i) / 10.0f;
        const float current = speed_shape(t);
        decel_monotonic = decel_monotonic && current <= previous + 1e-5f;
        previous = current;
    }
    check(accel_monotonic, "warp speed rises monotonically during acceleration");
    check(decel_monotonic, "warp speed falls monotonically during deceleration");

    check_near(progress(0.0f), 0.0f, 1e-6f,
               "warp progress starts at zero");
    check_near(progress(kSpoolSeconds), 1.0f, 1e-6f,
               "warp progress completes at the end of the spool");
    check(progress(kSpoolSeconds * 0.5f) > 0.4f
              && progress(kSpoolSeconds * 0.5f) < 0.6f,
          "warp progress is around half way at the midpoint");

    bool progress_monotonic = true;
    previous = 0.0f;
    for (int i = 1; i <= 62; i++) {
        const float current = progress(kSpoolSeconds * float(i) / 62.0f);
        progress_monotonic = progress_monotonic && current >= previous - 1e-5f;
        previous = current;
    }
    check(progress_monotonic, "warp progress is monotonic over the spool");
}

void test_corridor_end() {
    const Vector3 player { 1.0f, 2.0f, 3.0f };
    const Vector3 anchor { 1.0f, 2.0f, -999.0f };
    const Vector3 end = warp_driver::corridor_end_position(player, anchor);

    check_near(Vector3Distance(player, end),
               kWarpCorridorDistance - kWarpArrivalDistance, 0.5f,
               "corridor end sits the arrival offset short of the corridor span");

    const Vector3 end_direction =
        Vector3Normalize(Vector3Subtract(end, player));
    const Vector3 anchor_direction =
        Vector3Normalize(Vector3Subtract(anchor, player));
    check(Vector3Length(Vector3Subtract(end_direction, anchor_direction))
              < 1e-4f,
          "corridor end lies along the anchor direction");

    const Vector3 degenerate =
        warp_driver::corridor_end_position(player, player);
    check(Vector3Distance(degenerate, player) < 1e-5f,
          "corridor end returns the player when anchor coincides");
}

void test_warp_driver(const ship_class_def& cls, null_renderer& renderer) {
    warp_renderer warp("warp", 320, 180);
    warp_driver driver;

    ship vertical(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    check(!driver.start_alignment(
              vertical, Vector3 { 0.0f, 1000.0f, 0.0f }, true,
              scene_id::gate),
          "warp alignment rejects an anchor straight above the ship");
    check(!driver.active(), "rejected alignment leaves the warp idle");

    ship align_only(renderer, cls, { 0.0f, 0.0f, 0.0f }, 90.0f);
    warp_driver align_driver;
    check(align_driver.start_alignment(
              align_only, Vector3 { 0.0f, 0.0f, -4000.0f }, false,
              scene_id::fleet),
          "align-only command starts alignment");
    for (int i = 0; i < 200; i++) {
        align_driver.update(kStep, align_only, warp);
    }
    check(std::fabs(align_only.yaw_deg()) < 0.1f,
          "align-only turns the ship toward the anchor");
    check(!align_driver.spooling(),
          "align-only does not enter warp spooling");

    ship player(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    const Vector3 anchor { 0.0f, 0.0f, -4000.0f };
    const Vector3 start = player.position();
    check(driver.start_alignment(player, anchor, true, scene_id::gate),
          "warp command starts alignment");
    warp_driver::event alignment_event =
        driver.update(kStep, player, warp);
    check(alignment_event == warp_driver::event::started,
          "completed alignment fires the started event");
    check(driver.spooling(), "started event puts the driver into spooling");
    check(driver.destination() == scene_id::gate,
          "warp driver keeps its destination scene");
    check_near(warp.get_warp_factor(), 0.0f, 1e-5f,
               "spooling begins with no warp factor");
    check(Vector3Length(warp.get_velocity()) < 1e-5f,
          "spooling begins with no visual velocity");

    const Vector3 expected_end =
        warp_driver::corridor_end_position(start, anchor);
    warp_driver::event spool_event = warp_driver::event::none;
    bool tunnel_before_reveal = false;
    bool reveal_late = false;
    bool visual_exceeds_relativity = false;
    for (int i = 0; i < 400; i++) {
        const warp_driver::event event =
            driver.update(kStep, player, warp);
        if (driver.spooling()) {
            const float elapsed = driver.tunnel_time();
            if (elapsed > 1.0f && elapsed < 2.0f
                && driver.tunnel_amount() > 0.1f
                && driver.destination_reveal() == 0.0f) {
                tunnel_before_reveal = true;
            }
            if (elapsed > warp_timing::kSpoolSeconds - 1.0f) {
                if (driver.destination_reveal() > 0.5f) {
                    reveal_late = true;
                }
                const float visual = Vector3Length(warp.get_velocity());
                const float relativity =
                    Vector3Length(warp.get_relativity_velocity());
                if (visual > relativity + 0.02f) {
                    visual_exceeds_relativity = true;
                }
            }
        }
        if (event != warp_driver::event::none) {
            spool_event = event;
            break;
        }
    }
    check(tunnel_before_reveal,
          "tunnel fades in before the destination is revealed");
    check(reveal_late, "destination reveal opens late in the spool");
    check(visual_exceeds_relativity,
          "late spool keeps visual velocity above relativity velocity");
    check(spool_event == warp_driver::event::jump,
          "spooling finishes with the jump event");
    check_near(Vector3Distance(player.position(), expected_end), 0.0f, 0.01f,
               "jump places the ship at the corridor end");
    check(Vector3Length(warp.get_relativity_velocity()) < 1e-5f,
          "relativity velocity is zero at the jump");
    check(!driver.active(), "jump returns the driver to idle");

    driver.begin_arrival(player, warp);
    check(driver.active(), "begin_arrival enters the arriving stage");
    check(warp.get_warp_factor() > 0.0f,
          "arrival starts with a residual warp factor");
    check(Vector3Length(warp.get_relativity_velocity()) < 1e-5f,
          "arrival starts with zero relativity velocity");
    const Vector3 arrival_position = player.position();
    const float arrival_factor = warp.get_warp_factor();

    bool arrival_relativity_zero = true;
    bool arrival_visual_positive = false;
    warp_driver::event arrival_event = warp_driver::event::none;
    for (int i = 0; i < 300; i++) {
        const warp_driver::event event =
            driver.update(kStep, player, warp);
        if (Vector3Length(warp.get_relativity_velocity()) >= 1e-5f) {
            arrival_relativity_zero = false;
        }
        if (event == warp_driver::event::none
            && Vector3Length(warp.get_velocity()) > 0.01f) {
            arrival_visual_positive = true;
        }
        if (event != warp_driver::event::none) {
            arrival_event = event;
            break;
        }
    }
    check(driver.active() || arrival_event == warp_driver::event::finished,
          "arrival stays active until it finishes");
    check(arrival_relativity_zero,
          "arrival keeps relativity velocity at zero while fading");
    check(arrival_visual_positive,
          "arrival keeps visual velocity during the residual fade");
    check(arrival_event == warp_driver::event::finished,
          "arrival finishes with the finished event");
    check(!driver.active(), "finished arrival returns the driver to idle");
    check(Vector3Distance(player.position(), arrival_position) < 1e-5f,
          "arrival fade does not move the ship");
    check(warp.get_warp_factor() < 1e-5f,
          "arrival clears the warp factor");
    check(Vector3Length(warp.get_velocity()) < 1e-5f,
          "arrival clears the visual velocity");
    check(Vector3Length(warp.get_relativity_velocity()) < 1e-5f,
          "arrival clears the relativity velocity");
    check(arrival_factor > 0.0f, "arrival was observed with a residual factor");
}

void test_warp_in_ship(const ship_class_def& cls, null_renderer& renderer) {
    const Vector3 start { 0.0f, 0.0f, 0.0f };
    const Vector3 end { 0.0f, 0.0f, -600.0f };
    warp_in_ship unit(renderer, cls, start, end, 0.0f);

    check(Vector3Distance(unit.position(), start) < 1e-4f,
          "warp-in ship starts at its entry point");
    check_near(unit.yaw_deg(), 0.0f, 1e-4f,
               "warp-in ship keeps its entry yaw");

    for (int i = 0; i < 180; i++) {
        unit.update(kStep);
    }
    const float mid = (unit.position().z - start.z) / (end.z - start.z);
    check(mid > 0.35f && mid < 0.55f,
          "warp-in ship is about halfway through by three seconds");
    check(std::fabs(unit.position().x) < 1e-4f
              && std::fabs(unit.position().y) < 1e-4f,
          "warp-in ship stays on its entry line");

    for (int i = 0; i < 150; i++) {
        unit.update(kStep);
    }
    check(Vector3Distance(unit.position(), end) > 0.5f,
          "warp-in ship is still approaching at five and a half seconds");
    for (int i = 0; i < 60; i++) {
        unit.update(kStep);
    }
    check(Vector3Distance(unit.position(), end) < 0.01f,
          "warp-in ship settles at its endpoint");
    for (int i = 0; i < 60; i++) {
        unit.update(kStep);
    }
    check(Vector3Distance(unit.position(), end) < 0.01f,
          "warp-in ship stays at its endpoint after arrival");

    const ship_runtime_state arrived = unit.runtime_state();
    check(!arrived.warp_in_active,
          "arrived warp-in ship reports no active warp");
    warp_in_ship resumed_arrived(renderer, cls, start, end, 0.0f);
    resumed_arrived.restore_runtime_state(arrived);
    check(!resumed_arrived.warping()
              && Vector3Distance(resumed_arrived.position(), end) < 0.01f,
          "restoring an arrived ship does not replay the warp");

    warp_in_ship midway(renderer, cls, start, end, 0.0f);
    for (int i = 0; i < 180; i++) {
        midway.update(kStep);
    }
    const Vector3 midway_position = midway.position();
    const ship_runtime_state partial = midway.runtime_state();
    check(partial.warp_in_active,
          "mid-warp ship reports an active warp");
    warp_in_ship resumed(renderer, cls, start, end, 0.0f);
    resumed.restore_runtime_state(partial);
    check(resumed.warping()
              && Vector3Distance(resumed.position(), midway_position) < 0.01f,
          "restoring a mid-warp ship resumes from its saved progress");

    warp_in_ship dead(renderer, cls, start, end, 0.0f);
    dead.take_damage(1.0e6f);
    const ship_runtime_state dead_state = dead.runtime_state();
    warp_in_ship resumed_dead(renderer, cls, start, end, 0.0f);
    resumed_dead.restore_runtime_state(dead_state);
    check(resumed_dead.destroyed() && !resumed_dead.warping(),
          "restoring a destroyed ship does not replay the warp");
    dead.update(kStep);
    check(!dead.warping() && !dead.runtime_state().warp_in_active,
          "a destroyed ship stops warping in");
}

}

void run_warp_tests() {
    test_warp_timing();
    test_corridor_end();

    const ship_class_def* cls = find_ship_class("corvette_glb");
    check(cls != nullptr, "warp tests find the corvette class");
    if (!cls) {
        return;
    }
    null_renderer renderer;
    test_warp_driver(*cls, renderer);
    test_warp_in_ship(*cls, renderer);
}
