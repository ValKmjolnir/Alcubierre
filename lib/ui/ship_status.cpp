#include "ui/ship_status.hpp"

#include <raylib.h>

#include <cmath>
#include <cstdio>

#include "ship/ship_class.hpp"
#include "ui/durability_style.hpp"
#include "ui/ui_metrics.hpp"
#include "window.hpp"

namespace {

constexpr int kDialSize = 150;
constexpr int kMargin = 24;

constexpr float kGhostHoldSeconds = 0.35f;
constexpr float kGhostDecayPerSecond = 0.9f;

const Color kCapacitor { 70, 160, 255, 255 };
const Color kBackground { 10, 14, 20, 205 };
const Color kBorder { 0x00, 0xdd, 0xff, 90 };
const Color kTrack { 26, 32, 42, 230 };
const Color kText { 200, 210, 220, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kTooltipBackground { 8, 12, 18, 235 };
const Color kTooltipBorder { 0x00, 0xdd, 0xff, 160 };

void draw_tooltip(const Vector2& center, float radius, float s,
                  const int current[4], const int maximum[4]) {
    const int font = ui_scaled(11, s, 8);
    const int line_height = ui_scaled(16, s, 11);
    const int padding = ui_scaled(8, s, 4);
    const int width = ui_scaled(176, s, 120);
    const int height = 4 * line_height + padding * 2;
    const Rectangle tip {
        center.x - width * 0.5f,
        center.y - radius - height - float(ui_scaled(8, s, 4)),
        float(width),
        float(height)
    };
    DrawRectangleRec(tip, kTooltipBackground);
    DrawRectangleLinesEx(tip, 1.0f, kTooltipBorder);
    for (int i = 0; i < 4; i++) {
        const Color color = i < 3 ? durability_layer_color(i) : kCapacitor;
        const char* label = i < 3 ? durability_layer_label(i) : "CAPACITOR";
        const int row_y = int(tip.y) + padding + i * line_height;
        const int text_y = row_y + (line_height - font) / 2;
        DrawText(label, int(tip.x) + padding, text_y, font, color);
        char value[32];
        snprintf(value, sizeof(value), "%d / %d", current[i], maximum[i]);
        DrawText(value,
                 int(tip.x + tip.width) - padding
                     - MeasureText(value, font),
                 text_y, font, kText);
    }
}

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
    const int size = ui_scaled(kDialSize, m.hud_scale);
    const int margin = ui_scaled(kMargin, m.hud_scale);
    return {
        float(window_.width() - size) * 0.5f,
        float(window_.height() - size - margin),
        float(size),
        float(size)
    };
}

void ship_status::draw() const {
    const ui_metrics& m = ui_metrics_current();
    const float s = m.hud_scale;
    const Rectangle panel = bounds();
    const Vector2 center {
        panel.x + panel.width * 0.5f,
        panel.y + panel.height * 0.5f
    };
    const float radius = panel.width * 0.5f;
    const float ring_width = fmaxf(2.0f, radius * 0.085f);
    const float ring_radius[4] = {
        radius * 0.86f,
        radius * 0.70f,
        radius * 0.54f,
        radius * 0.38f
    };

    DrawCircleV(center, radius - 1.5f, kBackground);
    DrawRing(center, radius - 1.5f, radius, 0.0f, 360.0f, 64, kBorder);

    for (int i = 0; i < 4; i++) {
        const Color color = i < 3 ? durability_layer_color(i) : kCapacitor;
        const float r = ring_radius[i];
        const float inner = r - ring_width * 0.5f;
        const float outer = r + ring_width * 0.5f;
        DrawRing(center, inner, outer, 0.0f, 360.0f, 64, kTrack);
        if (ghost_[i] > 0.001f) {
            DrawRing(center, inner, outer, -90.0f,
                     -90.0f + 360.0f * ghost_[i], 64,
                     Fade(color, 0.35f));
        }
        if (fraction_[i] > 0.001f) {
            DrawRing(center, inner, outer, -90.0f,
                     -90.0f + 360.0f * fraction_[i], 64, color);
        }
    }

    const int value_font = ui_scaled(15, s, 9);
    const int label_font = ui_scaled(8, s, 6);
    char value[16];
    snprintf(value, sizeof(value), "%d", current_value_[3]);
    const int value_y = int(center.y) - value_font
        + ui_scaled(2, s, 1);
    DrawText(value,
             int(center.x)
                 - MeasureText(value, value_font) / 2,
             value_y, value_font, kCapacitor);
    const char* cap_label = "CAP";
    DrawText(cap_label,
             int(center.x)
                 - MeasureText(cap_label, label_font) / 2,
             value_y + value_font - ui_scaled(1, s, 0),
             label_font, kMuted);

    const Vector2 mouse = GetMousePosition();
    if (Vector2Distance(mouse, center) <= radius) {
        draw_tooltip(center, radius, s, current_value_, max_value_);
    }
}

bool ship_status::contains(int x, int y) const {
    const Rectangle panel = bounds();
    const Vector2 center {
        panel.x + panel.width * 0.5f,
        panel.y + panel.height * 0.5f
    };
    return Vector2Distance(
        Vector2 { float(x), float(y) },
        center) <= panel.width * 0.5f;
}
