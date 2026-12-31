#include <raylib.h>

#include <cstdio>

#include "ui/target_status.hpp"
#include "ui/ui_metrics.hpp"
#include "ui/durability_style.hpp"
#include "ui/lock_badge.hpp"
#include "ui/relation_style.hpp"
#include "combat/targetable.hpp"
#include "object/asteroid_field.hpp"
#include "ship/ore_def.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "window.hpp"

namespace {

constexpr int kPanelWidth = 168;
constexpr int kPanelHeight = 104;
constexpr int kMargin = 24;
constexpr int kPadding = 8;
constexpr int kRowHeight = 12;
constexpr int kRowGap = 5;
constexpr int kBarsTop = 50;
constexpr int kStatusBarClearance = 104;
constexpr int kRelationTagSize = 5;
constexpr int kRelationTagGap = 5;

constexpr float kGhostHoldSeconds = 0.35f;
constexpr float kGhostDecayPerSecond = 0.9f;

const Color kBackground { 10, 14, 20, 205 };
const Color kBorder { 0x00, 0xdd, 0xff, 90 };
const Color kHostile { 0xff, 0x6a, 0x5a, 255 };
const Color kMuted { 130, 140, 152, 255 };
const Color kAccent { 0x00, 0xdd, 0xff, 255 };

void format_distance(char* out, size_t size, float km) {
    if (km < 10.0f) {
        snprintf(out, size, "%.2f km", km);
    } else {
        snprintf(out, size, "%.1f km", km);
    }
}

void draw_right(const char* text, int right_x, int y, int font_size, Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size, color);
}

}

target_status::target_status(game_window& window) : window_(window) {}

void target_status::update_bar(int index, float fraction, float dt) {
    fraction_[index] = fraction;
    if (!initialized_) {
        ghost_[index] = fraction_[index];
        hold_[index] = 0.0f;
        return;
    }
    if (fraction_[index] < ghost_[index]) {
        if (hold_[index] > 0.0f) {
            hold_[index] -= dt;
        } else {
            ghost_[index] = fmaxf(
                fraction_[index], ghost_[index] - dt * kGhostDecayPerSecond);
        }
    } else {
        ghost_[index] = fraction_[index];
        hold_[index] = kGhostHoldSeconds;
    }
}

void target_status::update(float dt, const targetable* target, float distance_km,
                           float progress, bool locked, bool targeting_us,
                           float incoming_progress, bool incoming_locked,
                           float salvage_progress) {
    if (target != target_) {
        target_ = target;
        initialized_ = false;
    }

    distance_km_ = distance_km;
    progress_ = progress;
    locked_ = locked;
    targeting_us_ = targeting_us;
    incoming_progress_ = incoming_progress;
    incoming_locked_ = incoming_locked;
    salvage_progress_ = salvage_progress;

    if (!target_) {
        return;
    }

    if (target_->kind() == target_kind::ship) {
        const ship* ship_target = static_cast<const ship*>(target_);
        const ship_durability& current = ship_target->health();
        const ship_durability& maximum = ship_target->max_health();
        const float current_values[3] = {
            current.shield, current.armor, current.structure
        };
        const float maximum_values[3] = {
            maximum.shield, maximum.armor, maximum.structure
        };
        for (int i = 0; i < 3; i++) {
            update_bar(i, durability_fraction(current_values[i],
                                              maximum_values[i]), dt);
        }
    } else if (target_->kind() == target_kind::asteroid) {
        const asteroid_rock* rock = static_cast<const asteroid_rock*>(target_);
        update_bar(0, rock->reserve_fraction(), dt);
        update_bar(1, 0.0f, dt);
        update_bar(2, 0.0f, dt);
    } else {
        update_bar(0, 0.0f, dt);
        update_bar(1, 0.0f, dt);
        update_bar(2, 0.0f, dt);
    }
    initialized_ = true;
}

Rectangle target_status::bounds() const {
    const ui_metrics& m = ui_metrics_current();
    const int panel_width = ui_scaled(kPanelWidth, m.hud_scale);
    const int panel_height = ui_scaled(kPanelHeight, m.hud_scale);
    const int margin = ui_scaled(kMargin, m.hud_scale);
    const int clearance = ui_scaled(kStatusBarClearance, m.hud_scale);
    const float y = m.target_pin_top
        ? float(margin)
        : float(window_.height() - panel_height - clearance);
    return {
        float(window_.width() - panel_width - margin),
        y,
        float(panel_width),
        float(panel_height)
    };
}

void target_status::draw() const {
    if (!target_) {
        return;
    }

    const ui_metrics& m = ui_metrics_current();
    const float s = m.hud_scale;
    const int panel_width = ui_scaled(kPanelWidth, s);
    const int panel_height = ui_scaled(kPanelHeight, s);
    const int padding = ui_scaled(kPadding, s);
    const int row_height = ui_scaled(kRowHeight, s);
    const int row_gap = ui_scaled(kRowGap, s);
    const int bars_top = ui_scaled(kBarsTop, s);
    const int name_font = ui_scaled(14, s, 11);
    const int distance_font = ui_scaled(12, s, 9);
    const int label_font = ui_scaled(10, s, 9);

    const Rectangle panel = bounds();
    const int x = int(panel.x);
    const int y = int(panel.y);

    DrawRectangle(x, y, panel_width, panel_height, kBackground);
    DrawRectangleLines(x, y, panel_width, panel_height, kBorder);

    const ship_relation relation = target_->relation();
    const Color label_color = relation_color(relation);

    DrawText(target_->target_name(), x + padding,
             y + ui_scaled(7, s), name_font, WHITE);

    char distance[32];
    format_distance(distance, sizeof(distance), distance_km_);
    draw_right(distance, x + panel_width - padding,
               y + ui_scaled(9, s), distance_font, kAccent);

    const int label_y = y + ui_scaled(27, s);
    const int tag_size = ui_scaled(kRelationTagSize, s, 4);
    const int tag_gap = ui_scaled(kRelationTagGap, s, 4);
    DrawRectangle(x + padding, label_y + (label_font - tag_size) / 2,
                  tag_size, tag_size, label_color);
    const int label_x = x + padding + tag_size + tag_gap;
    DrawText(target_->target_type(), label_x, label_y, label_font, kMuted);

    if (targeting_us_) {
        const float badge_radius = fmaxf(3.0f, 5.0f * s);
        lock_badge::draw(
            { float(x + panel_width - padding - int(badge_radius)),
              float(y + ui_scaled(32, s)) },
            badge_radius, incoming_progress_, incoming_locked_,
            incoming_locked_ ? kHostile : Color { 255, 180, 88, 255 });
    }

    const int lock_y = y + ui_scaled(41, s);
    const int lock_width = panel_width - padding * 2;
    DrawRectangle(x + padding, lock_y, lock_width, 2,
                  Color { 26, 32, 42, 230 });
    const int lock_fill = locked_
        ? lock_width
        : int(lock_width * Clamp(progress_, 0.0f, 1.0f));
    if (lock_fill > 0) {
        DrawRectangle(x + padding, lock_y, lock_fill, 2,
                      locked_ ? Color { 0x00, 0xdd, 0xff, 180 } : kAccent);
    }

    const int bar_x = x + padding;
    const int bar_width = panel_width - padding * 2;

    if (target_->kind() == target_kind::ship) {
        for (int i = 0; i < 3; i++) {
            const int row_y = y + bars_top + i * (row_height + row_gap);
            const Color color = durability_layer_color(i);

            DrawRectangle(bar_x, row_y - 1, bar_width, row_height,
                          Color { 26, 32, 42, 230 });

            const int ghost_width = int(bar_width * ghost_[i]);
            if (ghost_width > 0) {
                DrawRectangle(bar_x, row_y - 1, ghost_width, row_height,
                              Fade(color, 0.35f));
            }

            const int fill_width = int(bar_width * fraction_[i]);
            if (fill_width > 0) {
                DrawRectangle(bar_x, row_y - 1, fill_width, row_height, color);
            }
        }
    } else if (target_->kind() == target_kind::asteroid) {
        const asteroid_rock* rock = static_cast<const asteroid_rock*>(target_);
        const Color color = rock->ore == ore_kind::iron
            ? Color { 204, 160, 112, 255 }
            : Color { 140, 204, 255, 255 };
        const int row_y = y + bars_top;
        DrawRectangle(bar_x, row_y - 1, bar_width, row_height,
                      Color { 26, 32, 42, 230 });
        const int ghost_width = int(bar_width * ghost_[0]);
        if (ghost_width > 0) {
            DrawRectangle(bar_x, row_y - 1, ghost_width, row_height,
                          Fade(color, 0.35f));
        }
        const int fill_width = int(bar_width * fraction_[0]);
        if (fill_width > 0) {
            DrawRectangle(bar_x, row_y - 1, fill_width, row_height, color);
        }
    } else if (target_->kind() == target_kind::wreck
               && salvage_progress_ >= 0.0f) {
        const int row_y = y + bars_top;
        DrawRectangle(bar_x, row_y - 1, bar_width, row_height,
                      Color { 26, 32, 42, 230 });
        const int fill_width =
            int(bar_width * Clamp(salvage_progress_, 0.0f, 1.0f));
        if (fill_width > 0) {
            DrawRectangle(bar_x, row_y - 1, fill_width, row_height, kAccent);
        }
    }
}

bool target_status::contains(int x, int y) const {
    if (!target_) {
        return false;
    }
    const Rectangle panel = bounds();
    return float(x) >= panel.x && float(x) < panel.x + panel.width
        && float(y) >= panel.y && float(y) < panel.y + panel.height;
}
