#include "ui/target_locks.hpp"

#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "combat/targetable.hpp"
#include "object/asteroid_field.hpp"
#include "ship/ore_def.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ui/asteroid_glyph.hpp"
#include "ui/durability_style.hpp"
#include "ui/relation_style.hpp"
#include "ui/sdf_shape.hpp"
#include "ui/ship_glyph.hpp"
#include "ui/ui_metrics.hpp"
#include "utils/units.hpp"
#include "window.hpp"

namespace {

constexpr int kDiscDiameter = 40;
constexpr int kHaloPadding = 3;
constexpr int kSlotGap = 5;
constexpr int kMargin = 24;
constexpr int kDistanceFont = 10;
constexpr int kDistanceGap = 2;
constexpr int kCardGap = 8;

const Color kBackground { 10, 14, 20, 215 };
const Color kBackgroundHover { 16, 22, 32, 235 };
const Color kBackgroundFocus { 14, 26, 38, 235 };
const Color kTrack { 26, 32, 42, 230 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 210, 220, 255 };
const Color kMuted { 130, 140, 150, 255 };

void format_distance(char* out, size_t size, float km) {
    if (km < 10.0f) {
        snprintf(out, size, "%.2f km", km);
    } else {
        snprintf(out, size, "%.1f km", km);
    }
}

Color target_accent(const targetable& target) {
    if (target.kind() == target_kind::asteroid) {
        const asteroid_rock& rock = static_cast<const asteroid_rock&>(target);
        return rock.ore == ore_kind::iron
            ? Color { 204, 160, 112, 255 }
            : Color { 140, 204, 255, 255 };
    }
    return relation_color(target.relation());
}

void target_fractions(const targetable& target, float fractions[3]) {
    fractions[0] = 0.0f;
    fractions[1] = 0.0f;
    fractions[2] = 0.0f;
    if (target.kind() == target_kind::ship) {
        const ship& target_ship = static_cast<const ship&>(target);
        const ship_durability& current = target_ship.health();
        const ship_durability& maximum = target_ship.max_health();
        fractions[0] = durability_fraction(current.shield, maximum.shield);
        fractions[1] = durability_fraction(current.armor, maximum.armor);
        fractions[2] = durability_fraction(
            current.structure, maximum.structure);
    } else if (target.kind() == target_kind::asteroid) {
        const asteroid_rock& rock = static_cast<const asteroid_rock&>(target);
        fractions[0] = rock.reserve_fraction();
    }
}

void draw_glyph(const targetable& target, Vector2 center, float radius,
                Color color) {
    if (target.kind() == target_kind::ship) {
        const ship& target_ship = static_cast<const ship&>(target);
        draw_ship_glyph(center, target_ship.ship_class().size,
                        fmaxf(0.85f, radius * 0.07f), color);
    } else if (target.kind() == target_kind::asteroid) {
        draw_asteroid_glyph(center, fmaxf(0.7f, radius * 0.055f), color);
    } else {
        sdf_shape::draw_disc(center, radius * 0.18f, color);
    }
}

}

target_locks::target_locks(game_window& window) : window_(window) {}

void target_locks::update(const ship* player, const targetable* focus,
                          const Rectangle& avoid) {
    focus_ = focus;
    entries_.clear();
    slots_.clear();
    bounds_ = {};
    if (!player) {
        return;
    }

    const int count = player->lock_count();
    for (int i = 0; i < count; i++) {
        const targetable* locked = player->lock_target(i);
        if (!locked || locked->destroyed()) {
            continue;
        }
        entry item;
        item.target = const_cast<targetable*>(locked);
        item.progress = player->lock_progress(i);
        item.locked = player->lock_complete(i);
        item.distance_km = units_to_km(
            Vector3Distance(player->position(), locked->aim_point()));
        entries_.push_back(item);
    }
    if (entries_.empty()) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    const float disc = float(ui_scaled(kDiscDiameter, s, 24));
    const float halo = float(ui_scaled(kHaloPadding, s, 2));
    const float gap = float(ui_scaled(kSlotGap, s, 2));
    const int margin = ui_scaled(kMargin, s, 12);
    distance_font_ = ui_scaled(kDistanceFont, s, 8);
    distance_gap_ = ui_scaled(kDistanceGap, s, 1);
    disc_radius_ = disc * 0.5f;
    halo_padding_ = halo;

    const float slot_width = disc + halo * 2.0f;
    const float slot_height = slot_width + float(distance_gap_ + distance_font_);
    const int entry_count = static_cast<int>(entries_.size());
    const float row_width = entry_count * slot_width
        + (entry_count - 1) * gap;
    const float right = float(window_.width() - margin);
    const float row_left = right - row_width;
    float row_y = float(margin);

    Rectangle candidate { row_left, row_y, row_width, slot_height };
    if (avoid.width > 0.0f && avoid.height > 0.0f
        && CheckCollisionRecs(candidate, avoid)) {
        row_y = avoid.y + avoid.height
            + float(ui_scaled(kCardGap, s, 4));
        candidate.y = row_y;
    }
    bounds_ = candidate;

    slots_.resize(entries_.size());
    for (int i = 0; i < entry_count; i++) {
        const float slot_x = right - (i + 1) * slot_width - i * gap;
        slot item;
        item.rect = { slot_x, row_y, slot_width, slot_height };
        item.center = {
            slot_x + slot_width * 0.5f,
            row_y + halo + disc_radius_
        };
        item.radius = disc_radius_;
        slots_[i] = item;
    }
}

void target_locks::draw() const {
    if (entries_.empty()) {
        return;
    }

    const Vector2 mouse = GetMousePosition();
    const float border = fmaxf(1.0f, disc_radius_ * 0.085f);
    const float ring_half = fmaxf(1.0f, disc_radius_ * 0.075f);
    const float ring_radii[3] = {
        disc_radius_ * 0.78f,
        disc_radius_ * 0.63f,
        disc_radius_ * 0.48f
    };

    for (size_t i = 0; i < entries_.size(); i++) {
        const entry& item = entries_[i];
        const slot& geometry = slots_[i];
        const bool focused = item.target == focus_;
        const bool hovered = Vector2Distance(
            mouse, geometry.center) <= geometry.radius + halo_padding_;
        const Color accent = target_accent(*item.target);

        const Color background = focused
            ? kBackgroundFocus
            : (hovered ? kBackgroundHover : kBackground);
        sdf_shape::draw_disc(geometry.center, geometry.radius, background);

        if (!item.locked) {
            sdf_shape::draw_ring(
                geometry.center, geometry.radius - border, geometry.radius,
                0.0f, 360.0f, Fade(accent, 0.25f));
            const float sweep = 360.0f * Clamp(item.progress, 0.0f, 1.0f);
            if (sweep > 0.0f) {
                sdf_shape::draw_ring(
                    geometry.center, geometry.radius - border,
                    geometry.radius, -90.0f, -90.0f + sweep, accent);
            }
            draw_glyph(*item.target, geometry.center, geometry.radius,
                       Fade(accent, 0.45f));
        } else {
            sdf_shape::draw_ring(
                geometry.center, geometry.radius - border, geometry.radius,
                0.0f, 360.0f, Fade(accent, 0.55f));
            float fractions[3] {};
            target_fractions(*item.target, fractions);
            for (int layer = 0; layer < 3; layer++) {
                const float r = ring_radii[layer];
                sdf_shape::draw_ring(
                    geometry.center, r - ring_half, r + ring_half,
                    0.0f, 360.0f, kTrack);
                const float fraction = fractions[layer];
                if (fraction > 0.001f) {
                    sdf_shape::draw_ring(
                        geometry.center, r - ring_half, r + ring_half,
                        -90.0f,
                        -90.0f + 360.0f * Clamp(fraction, 0.0f, 1.0f),
                        durability_layer_color(layer));
                }
            }
            draw_glyph(*item.target, geometry.center, geometry.radius, accent);
        }

        if (focused) {
            sdf_shape::draw_ring(
                geometry.center, geometry.radius + 1.5f,
                geometry.radius + halo_padding_, 0.0f, 360.0f, kAccent);
        }

        char label[32];
        format_distance(label, sizeof(label), item.distance_km);
        const int text_width = MeasureText(label, distance_font_);
        const int text_x = int(geometry.center.x) - text_width / 2;
        const int text_y = int(geometry.center.y + geometry.radius)
            + distance_gap_;
        DrawText(label, text_x + 1, text_y + 1, distance_font_,
                 Color { 0, 0, 0, 160 });
        DrawText(label, text_x, text_y, distance_font_,
                 focused ? kText : kMuted);
    }
}

bool target_locks::contains(int x, int y) const {
    if (entries_.empty()) {
        return false;
    }
    return CheckCollisionPointRec(
        Vector2 { float(x), float(y) }, bounds_);
}

targetable* target_locks::target_at(int x, int y) const {
    const Vector2 point { float(x), float(y) };
    for (size_t i = 0; i < slots_.size(); i++) {
        if (CheckCollisionPointRec(point, slots_[i].rect)) {
            return entries_[i].target;
        }
    }
    return nullptr;
}
