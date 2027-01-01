#include "ui/repair_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "drone/drone.hpp"
#include "scenes/grid_def.hpp"
#include "ship/station_repair.hpp"
#include "ui/close_button.hpp"
#include "ui/durability_style.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 520.0f;
constexpr float kPanelHeight = 400.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 58.0f;
constexpr float kSectionTitleHeight = 18.0f;
constexpr float kShipBarHeight = 22.0f;
constexpr float kSectionGap = 20.0f;
constexpr float kDroneRowHeight = 20.0f;
constexpr float kSummaryHeight = 16.0f;
constexpr float kActionHeight = 36.0f;
constexpr float kActionWidth = 240.0f;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kLocked { 255, 190, 90, 255 };
const Color kDanger { 255, 120, 110, 255 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kTrack { 26, 32, 42, 210 };
const Color kShadow { 0, 0, 0, 110 };

void draw_button(const Rectangle& rect, const char* label, bool enabled,
                 bool hovered, int font_size) {
    if (enabled && hovered) {
        DrawRectangleRec(rect, kButtonHover);
    } else {
        DrawRectangleRec(rect, enabled ? kButton : kButtonDisabled);
    }
    DrawRectangleLinesEx(rect, 1.0f,
                         enabled && hovered ? kAccent : kBorder);
    const int width = MeasureText(label, font_size);
    DrawText(label,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font_size) * 0.5f),
             font_size,
             enabled ? (hovered ? WHITE : kTextBright) : kMuted);
}

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

std::string station_display_name(scene_id station) {
    const grid_def& def = grid_def_for(station);
    return std::string(def.system) + " " + def.site;
}

}

void repair_window::open(const Rectangle& avoid) {
    visible_ = true;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    rect_ = compute_layout(avoid).panel;
}

void repair_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    rect_ = {};
}

bool repair_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

repair_window::layout repair_window::compute_layout(
    const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_height = float(GetScreenHeight());
    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float left = float(ui_window_left_limit()) + margin;
    const float available = avoid.x - gap - left;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)),
        screen_height - 2.0f * margin),
        float(ui_scaled(160, s)));
    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
    });
}

repair_window::layout repair_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);

    const int action_height = ui_scaled(int(kActionHeight), s, 22);
    const int action_top = int(panel.y + panel.height) - l.padding
        - action_height;
    const int action_width = std::min(
        ui_scaled(int(kActionWidth), s),
        int(panel.width) - 2 * l.padding);
    l.action = {
        panel.x + (panel.width - float(action_width)) * 0.5f,
        float(action_top),
        float(action_width),
        float(action_height)
    };

    const int summary_height = ui_scaled(int(kSummaryHeight), s, 12);
    l.summary_y = action_top - ui_scaled(6, s, 3) - summary_height;

    const int title_height = ui_scaled(int(kSectionTitleHeight), s, 12);
    const int section_gap = ui_scaled(int(kSectionGap), s, 12);
    l.ship_top = int(panel.y) + l.header_height + l.padding;
    l.ship_bar_height = ui_scaled(int(kShipBarHeight), s, 16);
    l.drone_top = l.ship_top + title_height
        + 3 * l.ship_bar_height + section_gap;
    l.drone_row_height = ui_scaled(int(kDroneRowHeight), s, 14);
    return l;
}

repair_window_result repair_window::update(
    const repair_window_context& ctx, const Rectangle& avoid) {
    repair_window_result result;
    if (!visible_) {
        return result;
    }
    const layout initial = compute_layout(avoid);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    if (int(rect_.width) != int(initial.panel.width)
        || int(rect_.height) != int(initial.panel.height)) {
        rect_ = initial.panel;
        dragging_ = false;
    }
    const float min_x = float(ui_window_left_limit());
    const float max_x = std::max(
        float(screen_width - int(rect_.width)), min_x);
    rect_.x = std::clamp(rect_.x, min_x, max_x);
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(screen_height - int(rect_.height), 0)));
    layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
        } else if (CheckCollisionPointRec(mouse, l.action)) {
            pressed_kind_ = press_kind::action;
        }
    }

    if (dragging_) {
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            dragging_ = false;
            pressed_kind_ = press_kind::none;
            return result;
        }
        rect_.x = std::clamp(
            mouse.x - drag_offset_.x, min_x,
            max_x);
        rect_.y = std::clamp(
            mouse.y - drag_offset_.y, 0.0f,
            float(std::max(screen_height - int(rect_.height), 0)));
        l = layout_for(rect_);
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind kind = pressed_kind_;
    pressed_kind_ = press_kind::none;

    if (kind == press_kind::close && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }
    if (kind != press_kind::action
        || !CheckCollisionPointRec(mouse, l.action)) {
        return result;
    }
    const player_ship_state empty;
    const player_ship_state& ship = ctx.ship ? *ctx.ship : empty;
    const station_repair_quote quote = station_repair_quote_for(
        ship, ctx.ship_current, ctx.ship_max, ctx.drone_durability_mult);
    if (quote.has_damage() && ctx.aurels >= quote.cost) {
        result.action = repair_window_action::repair;
    }
    return result;
}

void repair_window::draw(const repair_window_context& ctx) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int section_font = ui_scaled(11, s, 9);
    const int row_font = ui_scaled(11, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int button_font = ui_scaled(12, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);
    const int right_x = int(l.panel.x + l.panel.width) - l.padding - 2;

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    DrawText("REPAIR SERVICE", x + l.padding, y + ui_scaled(8, s),
             title_font, kTextBright);
    char subtitle[160];
    snprintf(subtitle, sizeof(subtitle), "STATION: %s   AURELS %d",
             station_display_name(ctx.station).c_str(), ctx.aurels);
    DrawText(subtitle, x + l.padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const player_ship_state empty;
    const player_ship_state& ship = ctx.ship ? *ctx.ship : empty;
    const station_repair_quote quote = station_repair_quote_for(
        ship, ctx.ship_current, ctx.ship_max, ctx.drone_durability_mult);

    const int title_height = ui_scaled(int(kSectionTitleHeight), s, 12);
    char ship_title[96];
    snprintf(ship_title, sizeof(ship_title), "SHIP  %s",
             ctx.ship_name ? ctx.ship_name : "UNKNOWN");
    DrawText(ship_title, x + l.padding, l.ship_top, section_font, kAccent);

    const float current[3] = {
        ctx.ship_current.shield,
        ctx.ship_current.armor,
        ctx.ship_current.structure,
    };
    const float maximum[3] = {
        ctx.ship_max.shield,
        ctx.ship_max.armor,
        ctx.ship_max.structure,
    };
    const int label_width = ui_scaled(64, s, 42);
    const int value_width = ui_scaled(96, s, 64);
    const int bar_x = x + l.padding + label_width;
    const int bar_width = std::max(
        width - 2 * l.padding - label_width - value_width, 0);
    for (int i = 0; i < 3; i++) {
        const int row_y = l.ship_top + title_height + i * l.ship_bar_height;
        const int text_y = row_y + (l.ship_bar_height - row_font) / 2;
        DrawText(durability_layer_label(i), x + l.padding, text_y,
                 row_font, durability_layer_color(i));
        const int bar_height = ui_scaled(10, s, 6);
        const int bar_y = row_y + (l.ship_bar_height - bar_height) / 2;
        DrawRectangle(bar_x, bar_y, bar_width, bar_height, kTrack);
        const float fraction = durability_fraction(current[i], maximum[i]);
        const int fill = int(float(bar_width) * fraction + 0.5f);
        if (fill > 0) {
            DrawRectangle(bar_x, bar_y, fill, bar_height,
                          durability_layer_color(i));
        }
        char value[48];
        snprintf(value, sizeof(value), "%d / %d",
                 int(std::lround(current[i])),
                 int(std::lround(maximum[i])));
        draw_right(value, right_x, text_y, row_font, kText);
    }

    const int divider_y = l.drone_top - ui_scaled(10, s, 6);
    DrawRectangle(x + l.padding, divider_y,
                  width - 2 * l.padding, 1, kDivider);

    char drone_title[96];
    if (quote.drone_count <= 0) {
        snprintf(drone_title, sizeof(drone_title), "DRONES");
    } else if (quote.damaged_drones > 0) {
        snprintf(drone_title, sizeof(drone_title),
                 "DRONES  %d IN BAY  %d DAMAGED",
                 quote.drone_count, quote.damaged_drones);
    } else {
        snprintf(drone_title, sizeof(drone_title),
                 "DRONES  %d IN BAY  ALL FULL", quote.drone_count);
    }
    DrawText(drone_title, x + l.padding, l.drone_top, section_font,
             kAccent);

    const int drone_rows_top = l.drone_top + title_height;
    const drone_def* defs = drone_definitions();
    const int def_count = drone_definition_count();
    int drawn = 0;
    for (int i = 0; i < def_count; i++) {
        int count = 0;
        int damaged = 0;
        for (const player_drone_state& entry : ship.drones) {
            if (entry.drone_id != defs[i].id) {
                continue;
            }
            count++;
            const ship_durability full =
                drone_full_health(defs[i], ctx.drone_durability_mult);
            if (entry.health.shield < full.shield - 0.01f
                || entry.health.armor < full.armor - 0.01f
                || entry.health.structure < full.structure - 0.01f) {
                damaged++;
            }
        }
        if (count <= 0) {
            continue;
        }
        const int row_y = drone_rows_top
            + drawn * l.drone_row_height;
        const int text_y = row_y
            + (l.drone_row_height - row_font) / 2;
        char name[64];
        snprintf(name, sizeof(name), "%s x%d", defs[i].name, count);
        DrawText(name, x + l.padding, text_y, row_font, kText);
        if (damaged > 0) {
            char status[48];
            snprintf(status, sizeof(status), "%d DAMAGED", damaged);
            draw_right(status, right_x, text_y, row_font, kLocked);
        } else {
            draw_right("FULL", right_x, text_y, row_font, kReady);
        }
        drawn++;
    }
    if (drawn == 0) {
        const int text_y = drone_rows_top
            + (l.drone_row_height - row_font) / 2;
        DrawText("NO DRONES IN BAY", x + l.padding, text_y,
                 row_font, kMuted);
    }

    char summary[128];
    if (!quote.has_damage()) {
        snprintf(summary, sizeof(summary), "ALL SYSTEMS NOMINAL");
        DrawText(summary, x + l.padding, l.summary_y, small_font,
                 kAccentMuted);
    } else {
        snprintf(summary, sizeof(summary), "TOTAL COST %d AURELS",
                 quote.cost);
        DrawText(summary, x + l.padding, l.summary_y, small_font,
                 ctx.aurels >= quote.cost ? kAccentMuted : kDanger);
        if (ctx.aurels < quote.cost) {
            draw_right("INSUFFICIENT AURELS", right_x, l.summary_y,
                       small_font, kDanger);
        }
    }

    const bool can_repair = quote.has_damage() && ctx.aurels >= quote.cost;
    draw_button(l.action, "REPAIR ALL", can_repair,
                CheckCollisionPointRec(mouse, l.action), button_font);
}
