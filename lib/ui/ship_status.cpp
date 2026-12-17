#include <raylib.h>

#include <cstdio>

#include "ui/durability_style.hpp"
#include "ui/ship_status.hpp"
#include "ui/ui_metrics.hpp"
#include "ship/ship_class.hpp"
#include "window.hpp"

namespace {

constexpr int kPanelWidth = 460;
constexpr int kPanelHeight = 84;
constexpr int kMargin = 24;
constexpr int kPadding = 8;
constexpr int kLabelWidth = 84;
constexpr int kValueWidth = 96;
constexpr int kRowHeight = 14;
constexpr int kRowGap = 6;
constexpr int kRowTop = 6;

constexpr float kGhostHoldSeconds = 0.35f;
constexpr float kGhostDecayPerSecond = 0.9f;

const Color kCapacitor { 70, 160, 255, 255 };

}

ship_status::ship_status(game_window& window) : window_(window) {}

void ship_status::update_layer(int index, float fraction, float dt, float hold_seconds) {
    if (fraction < ghost_[index]) {
        if (hold_[index] > 0.0f) {
            hold_[index] -= dt;
        } else {
            ghost_[index] = fmaxf(fraction, ghost_[index] - dt * kGhostDecayPerSecond);
        }
    } else {
        ghost_[index] = fraction;
        hold_[index] = hold_seconds;
    }
}

void ship_status::update(float dt, const ship_durability& current,
                         const ship_durability& maximum,
                         float capacitor, float capacitor_max) {
    const float shield = durability_fraction(current.shield, maximum.shield);
    const float armor = durability_fraction(current.armor, maximum.armor);
    const float structure = durability_fraction(current.structure, maximum.structure);

    fraction_[0] = shield;
    fraction_[1] = armor;
    fraction_[2] = structure;
    fraction_[3] = durability_fraction(capacitor, capacitor_max);

    current_value_[0] = int(current.shield);
    current_value_[1] = int(current.armor);
    current_value_[2] = int(current.structure);
    current_value_[3] = int(capacitor);
    max_value_[0] = int(maximum.shield);
    max_value_[1] = int(maximum.armor);
    max_value_[2] = int(maximum.structure);
    max_value_[3] = int(capacitor_max);

    for (int i = 0; i < 4; i++) {
        if (!initialized_) {
            ghost_[i] = fraction_[i];
            hold_[i] = 0.0f;
        }
        update_layer(i, fraction_[i], dt, kGhostHoldSeconds);
    }
    initialized_ = true;
}

Rectangle ship_status::bounds() const {
    const ui_metrics& m = ui_metrics_current();
    const int panel_width = ui_scaled(kPanelWidth, m.hud_scale);
    const int panel_height = ui_scaled(kPanelHeight, m.hud_scale);
    const int margin = ui_scaled(kMargin, m.hud_scale);
    return {
        float(window_.width() - panel_width) * 0.5f,
        float(window_.height() - panel_height - margin),
        float(panel_width),
        float(panel_height)
    };
}

void ship_status::draw() const {
    const ui_metrics& m = ui_metrics_current();
    const float s = m.hud_scale;
    const int panel_width = ui_scaled(kPanelWidth, s);
    const int panel_height = ui_scaled(kPanelHeight, s);
    const int padding = ui_scaled(kPadding, s);
    const int label_width = ui_scaled(kLabelWidth, s);
    const int value_width = ui_scaled(kValueWidth, s);
    const int row_height = ui_scaled(kRowHeight, s);
    const int row_gap = ui_scaled(kRowGap, s);
    const int row_top = ui_scaled(kRowTop, s);
    const int label_font = ui_scaled(12, s, 9);
    const int value_font = ui_scaled(12, s, 9);

    const Rectangle panel = bounds();
    const int x = int(panel.x);
    const int y = int(panel.y);

    DrawRectangle(x, y, panel_width, panel_height, Color { 10, 14, 20, 205 });
    DrawRectangleLines(x, y, panel_width, panel_height, Color { 0x00, 0xdd, 0xff, 90 });

    const int bar_x = x + padding + label_width;
    const int bar_width = panel_width - padding * 2 - label_width - value_width;

    for (int i = 0; i < 4; i++) {
        const int row_y = y + row_top + i * (row_height + row_gap);
        const Color color = (i < 3) ? durability_layer_color(i) : kCapacitor;
        const char* label = (i < 3) ? durability_layer_label(i) : "CAPACITOR";
        const float fraction = fraction_[i];

        const Color label_color = (fraction > 0.0f) ? color : Color { 110, 120, 132, 255 };
        DrawText(label, x + padding,
                 row_y + (row_height - label_font) / 2,
                 label_font, label_color);

        DrawRectangle(bar_x, row_y, bar_width, row_height, Color { 26, 32, 42, 230 });

        const int ghost_width = int(bar_width * ghost_[i]);
        if (ghost_width > 0) {
            DrawRectangle(bar_x, row_y, ghost_width, row_height, Fade(color, 0.35f));
        }

        const int fill_width = int(bar_width * fraction);
        if (fill_width > 0) {
            DrawRectangle(bar_x, row_y, fill_width, row_height, color);
        }

        char value[32];
        snprintf(value, sizeof(value), "%d/%d", current_value_[i], max_value_[i]);
        DrawText(value,
                 x + panel_width - padding - MeasureText(value, value_font),
                 row_y + (row_height - value_font) / 2,
                 value_font,
                 Color { 200, 210, 220, 255 });
    }
}

bool ship_status::contains(int x, int y) const {
    const Rectangle panel = bounds();
    return float(x) >= panel.x && float(x) < panel.x + panel.width
        && float(y) >= panel.y && float(y) < panel.y + panel.height;
}
