#include <raylib.h>

#include <string>

#include "test_check.hpp"

#include "exploration/anomaly.hpp"
#include "exploration/scan.hpp"
#include "ship/player_fleet.hpp"
#include "skills/skill.hpp"
#include "ui/scanner_window.hpp"
#include "ui/cargo_window.hpp"
#include "ui/drone_window.hpp"
#include "ui/modal_stack.hpp"
#include "ui/side_bar.hpp"
#include "ui/player_info_window.hpp"
#include "ui/station_panel.hpp"
#include "ui/text_wrap.hpp"
#include "ui/ui_metrics.hpp"
#include "utils/shader_manager.hpp"

namespace {

class fake_layer: public modal_layer {
public:
    bool vis = true;
    bool capture = true;
    bool blocks = false;
    bool consume_escape = false;
    bool consume_right_click = false;
    int escape_calls = 0;
    int right_click_calls = 0;

    bool visible() const override { return vis; }
    bool captures_pointer() const override { return capture; }
    bool blocks_settings_input() const override { return blocks; }
    bool on_escape() override {
        escape_calls++;
        return consume_escape;
    }
    bool on_right_click() override {
        right_click_calls++;
        return consume_right_click;
    }
};

void test_modal_stack() {
    {
        modal_stack stack;
        check(!stack.pointer_blocked(), "empty modal stack does not block pointer");
        check(!stack.settings_input_blocked(),
              "empty modal stack does not block settings input");
        check(!stack.escape(), "empty modal stack does not consume escape");
        check(!stack.right_click(),
              "empty modal stack does not consume right click");
    }

    {
        modal_stack stack;
        fake_layer layer;
        layer.capture = true;
        layer.vis = false;
        stack.add(layer);
        check(!stack.pointer_blocked(),
              "hidden layer does not block the pointer");

        layer.vis = true;
        check(stack.pointer_blocked(),
              "visible pointer-capturing layer blocks the pointer");

        layer.capture = false;
        check(!stack.pointer_blocked(),
              "visible layer without pointer capture does not block");

        layer.blocks = true;
        check(stack.settings_input_blocked(),
              "visible blocking layer blocks settings input");
        layer.vis = false;
        check(!stack.settings_input_blocked(),
              "hidden blocking layer does not block settings input");
    }

    {
        modal_stack stack;
        fake_layer bottom;
        fake_layer top;
        stack.add(bottom);
        stack.add(top);

        bottom.consume_escape = true;
        top.consume_escape = true;
        check(stack.escape(), "escape consumed by the top layer returns true");
        check(top.escape_calls == 1 && bottom.escape_calls == 0,
              "escape is delivered only to the top consuming layer");

        top.consume_escape = false;
        check(stack.escape(),
              "escape falls through to a lower consuming layer");
        check(top.escape_calls == 2 && bottom.escape_calls == 1,
              "escape reaches the lower layer when the top declines");

        bottom.consume_escape = false;
        check(!stack.escape(), "escape returns false when no layer consumes it");
        check(top.escape_calls == 3 && bottom.escape_calls == 2,
              "every layer is asked when none consumes escape");

        top.consume_right_click = true;
        bottom.consume_right_click = true;
        check(stack.right_click(), "right click consumed by the top layer");
        check(top.right_click_calls == 1 && bottom.right_click_calls == 0,
              "right click stops at the top consuming layer");

        top.consume_right_click = false;
        check(stack.right_click(),
              "right click falls through to a lower consuming layer");
        check(top.right_click_calls == 2 && bottom.right_click_calls == 1,
              "right click reaches the lower layer when the top declines");

        bottom.capture = false;
        top.capture = true;
        top.vis = true;
        check(stack.pointer_claimed_above(bottom),
              "an upper layer owning the pointer claims it from lower layers");
        check(!stack.pointer_claimed_above(top),
              "the top layer is not blocked by layers above it");
        top.vis = false;
        check(!stack.pointer_claimed_above(bottom),
              "a hidden upper layer does not claim the pointer");
        top.vis = true;
        top.capture = false;
        check(!stack.pointer_claimed_above(bottom),
              "an upper layer outside the pointer does not claim it");
    }

    {
        modal_stack stack;
        fake_layer lower;
        fake_layer raised;
        fake_layer ceiling;
        lower.vis = false;
        lower.capture = false;
        raised.vis = true;
        raised.capture = true;
        ceiling.vis = false;
        ceiling.capture = false;
        stack.add(lower);
        stack.add(raised);
        stack.add(ceiling);

        stack.raise_before(lower, ceiling);
        check(stack.layers().size() == 3
                  && stack.layers()[0] == &raised
                  && stack.layers()[1] == &lower
                  && stack.layers()[2] == &ceiling,
              "raising moves a window just below the popup ceiling");
        check(stack.top_pointer_layer() == &raised,
              "top pointer layer picks the highest visible capturing window");

        stack.capture_pointer(lower);
        check(stack.pointer_capture() == &lower,
              "pointer capture records the dragging layer");
        check(!stack.pointer_claimed_above(lower),
              "the captured layer keeps receiving input over upper layers");
        check(stack.pointer_claimed_above(raised),
              "other layers defer while a pointer capture is active");
        check(stack.pointer_blocked(),
              "an active pointer capture blocks scene input");
        stack.release_pointer();
        check(stack.pointer_capture() == nullptr,
              "releasing clears the pointer capture");
    }
}

void test_text_wrap() {
    const int font = 12;
    check(wrap_text("alpha\nbeta", font, 1000) == "alpha\nbeta",
          "text wrap preserves hard newlines");
    check(wrap_text("", font, 100) == "", "text wrap preserves empty text");

    const std::string long_word = "supercalifragilisticexpialidocious";
    check(wrap_text(long_word, font, 20) == long_word,
          "text wrap does not split a word longer than the width");

    const std::string text = "alpha beta gamma delta epsilon";
    const int width = MeasureText("alpha beta", font);
    const std::string wrapped = wrap_text(text, font, width);
    check(wrapped.find('\n') != std::string::npos,
          "text wrap breaks a line wider than the limit");

    std::string flattened;
    bool lines_fit = true;
    size_t start = 0;
    while (start <= wrapped.size()) {
        const size_t end = wrapped.find('\n', start);
        const size_t length = end == std::string::npos
            ? wrapped.size() - start
            : end - start;
        const std::string line = wrapped.substr(start, length);
        if (!line.empty() && MeasureText(line.c_str(), font) > width
            && line.find(' ') != std::string::npos) {
            lines_fit = false;
        }
        if (!flattened.empty()) {
            flattened += ' ';
        }
        flattened += line;
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    check(lines_fit, "wrapped lines fit the width unless they are one word");
    check(flattened == text, "text wrap keeps every word in order");

    const std::string orphan_text = "WWWWWWWWW BBB CCC";
    const int orphan_width = MeasureText("WWWWWWWWW BBB", font);
    const std::string orphan_wrapped = wrap_text(
        orphan_text, font, orphan_width);
    const size_t last_break = orphan_wrapped.rfind('\n');
    check(last_break != std::string::npos,
          "orphan reflow still wraps the paragraph");
    const std::string last_line = last_break == std::string::npos
        ? std::string()
        : orphan_wrapped.substr(last_break + 1);
    check(last_line.find(' ') != std::string::npos,
          "text wrap reflows to avoid a single orphan word on the last line");
}

void test_ui_metrics() {
    const ui_metrics& m = ui_metrics_current();
    check_near(m.hud_scale, 0.68f, 1e-4f,
               "hidden 320x180 window selects the compact profile");
    check_near(m.menu_scale, 0.72f, 1e-4f,
               "compact profile keeps its menu scale");
    check(m.menu_min_width == 300,
          "compact profile keeps its minimum menu width");
    check(m.start_button_width == 220,
          "compact profile keeps its start button width");
    check(m.start_button_height == 30,
          "compact profile keeps its start button height");
    check(m.start_button_gap == 10,
          "compact profile keeps its start button gap");
    check(m.target_pin_top == 1,
          "compact profile pins target cards to the top");
    check(m.broadcast_max_lines == 4,
          "compact profile limits broadcast lines");

    check(ui_scaled(240, 1.0f) == 240,
          "ui_scaled rounds base by scale");
    check(ui_scaled(20, 0.68f) == 14,
          "ui_scaled rounds to the nearest integer");
    check(ui_scaled(1, 0.4f, 5) == 5,
          "ui_scaled enforces the minimum");
    check(ui_scaled(0, 1.0f) == 1,
          "ui_scaled defaults to a minimum of one");
}

}

void test_cargo_window() {
    check(side_bar::action_for(0) == side_bar_action::player_info,
          "sidebar exposes player information at the top");
    check(side_bar::action_for(1) == side_bar_action::map,
          "sidebar keeps the star map after player information");
    check(side_bar::action_for(2) == side_bar_action::scan,
          "sidebar exposes the probe scanner after the map entry");
    check(side_bar::action_for(4) == side_bar_action::targets,
          "sidebar keeps targets before the drone entry");
    check(side_bar::action_for(5) == side_bar_action::drones,
          "sidebar exposes the drone bay after targets");
    check(side_bar::action_for(6) == side_bar_action::hold,
          "sidebar exposes a hold entry after drones");
    check(side_bar::action_for(7) == side_bar_action::photo
              && side_bar::action_for(8) == side_bar_action::menu,
          "sidebar entries after the hold keep their order");
    check(side_bar::width() > 0, "sidebar width stays positive");

    player_fleet fleet;
    player_ship_state& corvette = fleet.at(0);
    cargo_window hold;
    check(!hold.visible(), "cargo window starts hidden");
    hold.open("SHIP HOLD", "Corvette  /  FRIGATE");
    hold.update(corvette.cargo);
    check(hold.visible(), "opening the cargo window makes it visible");
    check(hold.item_count() == 0, "empty cargo window reports zero items");
    check(hold.bounds().width > 0.0f && hold.bounds().height > 0.0f,
          "cargo window computes a positive panel size");
    hold.close();
    check(!hold.visible(), "closing leaves the cargo window hidden");

    hold.open("SHIP HOLD", "Corvette  /  FRIGATE");
    player_fleet_add_cargo(corvette, "pulse_laser_s", 2);
    player_fleet_add_cargo(corvette, "autocannon_s", 1);
    hold.update(corvette.cargo);
    check(hold.item_count() == 2, "cargo window lists the provided items");
    check(hold.visible_rows() > 0, "cargo window reserves at least one item row");
    check(hold.bounds().x >= 0.0f && hold.bounds().y >= 0.0f
              && hold.bounds().x + hold.bounds().width <= 320.0f + 1e-3f
              && hold.bounds().y + hold.bounds().height <= 180.0f + 1e-3f,
          "cargo window panel stays inside the screen");
    hold.close();
    check(!hold.visible(), "closing the cargo window hides it");

    hold.open("INVENTORY", "Corvette  /  FRIGATE");
    std::vector<cargo_entry> station_items;
    station_items.push_back(cargo_entry { "iron_ore", 5 });
    const cargo_window_result combined =
        hold.update(corvette.cargo, &station_items, true);
    check(combined.direction == cargo_transfer::none,
          "dual cargo window idles without clicks");
    check(hold.visible() && hold.visible_rows() > 0,
          "dual cargo window keeps the ship hold pane visible");
    hold.close();
}

void test_player_info_window_ui() {
    check(station_panel::action_for(0) == station_panel_action::hangar,
          "station panel starts with the hangar button");
    check(station_panel::action_for(3) == station_panel_action::clone,
          "clone follows missions on the station panel");
    check(station_panel::action_for(4) == station_panel_action::repair,
          "repair service follows clone on the station panel");
    check(station_panel::action_for(5) == station_panel_action::undock,
          "undock stays the last station panel action");
    check(station_panel::action_for(6) == station_panel_action::none,
          "station panel ignores out-of-range buttons");

    skill_state skills;
    skill_state_init(skills);
    clone_state clone;
    clone_state_init(clone);
    player_info_context ctx;
    ctx.aurels = 1000;
    ctx.ship_name = "Corvette";
    ctx.region = "VERGE";
    ctx.system = "KEPLER";
    ctx.site = "GRID";
    player_info_window window;
    check(!window.visible(), "player info window starts hidden");
    window.open();
    check(window.visible(), "opening the player info window makes it visible");
    const player_info_result idle = window.update(skills, clone, ctx);
    check(idle.action == player_info_action::none,
          "player info window idles without clicks");
    window.close();
    check(!window.visible(), "closing the player info window hides it");
}

void test_drone_window_ui() {
    drone_window window;
    check(!window.visible(), "drone window starts hidden");
    window.open();
    check(window.visible(), "opening the drone window makes it visible");
    player_ship_state state;
    state.class_id = "corvette_glb";
    std::vector<drone*> none;
    drone_window_context context;
    context.ship_state = &state;
    context.deployed = &none;
    check(window.update(context).action == drone_window_action::none,
          "drone window idles without clicks");
    window.close();
    check(!window.visible(), "closing the drone window hides it");
}

void test_scanner_window_ui() {
    scan_state scan;
    scan_state_init(scan);
    anomaly_state anomalies;
    anomaly_state_init(anomalies);
    scanner_window window;
    check(!window.visible(), "scanner window starts hidden");
    window.open();
    check(window.visible(), "opening the scanner window makes it visible");
    scanner_probe_info probes;
    probes.in_space = 0;
    probes.in_cargo = 20;
    check(window.update(scan, anomalies, probes, "KEPLER").action
              == scanner_action::none,
          "scanner window idles without clicks");
    window.close();
    check(!window.visible(), "closing the scanner window hides it");
}

void test_status_dial_shader() {
    auto res = shader_manager::instance().load(
        "status_dial.vs", "status_dial.fs");
    check(res.success, "status dial shader compiles");
    if (res.success) {
        check(GetShaderLocation(res.shader, "u_ring_radius[0]") >= 0,
              "status dial shader exposes the ring radius array");
        check(GetShaderLocation(res.shader, "u_colors[0]") >= 0,
              "status dial shader exposes the ring color array");
    }

    auto shape_res = shader_manager::instance().load(
        "sdf_shape.vs", "sdf_shape.fs");
    check(shape_res.success, "SDF shape shader compiles");
    if (shape_res.success) {
        check(GetShaderLocation(shape_res.shader, "u_rect") >= 0,
              "SDF shape shader exposes the bounding rect");
        check(GetShaderLocation(shape_res.shader, "u_params") >= 0,
              "SDF shape shader exposes ring and arc parameters");
        check(GetShaderLocation(shape_res.shader, "u_color") >= 0,
              "SDF shape shader exposes the color");
    }

    auto stroke_res = shader_manager::instance().load(
        "sdf_stroke.vs", "sdf_stroke.fs");
    check(stroke_res.success, "SDF stroke shader compiles");
}

void run_ui_tests() {
    test_modal_stack();
    test_text_wrap();
    test_ui_metrics();
    test_status_dial_shader();
    test_cargo_window();
    test_player_info_window_ui();
    test_drone_window_ui();
    test_scanner_window_ui();
}
