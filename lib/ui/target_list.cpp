#include "ui/target_list.hpp"

#include <raymath.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "combat/targetable.hpp"
#include "object/asteroid_field.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ui/asteroid_glyph.hpp"
#include "ui/lock_badge.hpp"
#include "ui/location_tag.hpp"
#include "ui/relation_style.hpp"
#include "ui/ship_glyph.hpp"
#include "utils/units.hpp"

namespace {

constexpr int kPanelWidth = 340;
constexpr int kPanelHeightMin = 96;
constexpr int kPanelHeightMax = 320;
constexpr int kPadding = 10;
constexpr int kColumnGap = 8;
constexpr int kTypeColumn = 148;
constexpr int kStatusColumn = 246;
constexpr int kHeaderOffset = ui_window::kTitleHeight + 6;
constexpr int kRowsTop = kHeaderOffset + 16;
constexpr int kRowHeight = 18;

int visible_rows(int panel_height) {
    const int usable = panel_height - kRowsTop - 6;
    return usable > 0 ? usable / kRowHeight : 0;
}

const Color kText { 200, 210, 220, 255 };
const Color kMuted { 130, 140, 152, 255 };
const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowSelected { 0x00, 0xdd, 0xff, 26 };

void format_distance(char* out, size_t size, float km) {
    if (km < 10.0f) {
        snprintf(out, size, "%.2f km", km);
    } else {
        snprintf(out, size, "%.1f km", km);
    }
}

void draw_ellipsized(const char* text, int x, int y, int font_size,
                     int max_width, Color color) {
    if (MeasureText(text, font_size) <= max_width) {
        DrawText(text, x, y, font_size, color);
        return;
    }
    constexpr const char* kEllipsis = "...";
    std::string trimmed = text;
    while (!trimmed.empty()
           && MeasureText((trimmed + kEllipsis).c_str(), font_size)
               > max_width) {
        trimmed.pop_back();
    }
    const std::string clipped = trimmed + kEllipsis;
    DrawText(clipped.c_str(), x, y, font_size, color);
}

}

target_list::target_list()
    : panel(location_tag::left(), location_tag::bottom() + 11,
            kPanelWidth, kPanelHeightMin, Color { 8, 12, 18, 215 }) {
    panel.set_title("TARGETS");
    panel.set_draggable(true);
    panel.set_closable(true);
    panel.set_avoid_left_hud(true);
    panel.set_border(Color { 0x00, 0xdd, 0xff, 150 });
}

bool target_list::take_close_request() {
    const bool requested = close_requested_;
    close_requested_ = false;
    return requested;
}

void target_list::set_visible(bool flag) {
    panel.set_visible(flag);
    if (!flag) {
        pressed_target_ = nullptr;
    }
}

bool target_list::is_lockable(const targetable& target, const ship* player) {
    if (target.destroyed()) {
        return false;
    }
    if (target.kind() == target_kind::ship) {
        return target.relation() == ship_relation::hostile;
    }
    return player != nullptr && player->has_mining_weapon();
}

int target_list::row_at(int x, int y) const {
    const int left = panel.x() + 1;
    const int right = panel.x() + panel.width() - 1;
    if (x < left || x > right) {
        return -1;
    }

    const int top = panel.y() + kRowsTop;
    if (y < top) {
        return -1;
    }

    const int index = (y - top) / kRowHeight;
    if (index < 0 || index >= static_cast<int>(rows_.size())
        || index >= visible_rows(panel.height())) {
        return -1;
    }
    return index;
}

targetable* target_list::update(const std::vector<ship*>& ships,
                                const std::vector<asteroid_rock*>& asteroids,
                                const targetable* target,
                                const Vector3& player_position,
                                const ship* player,
                                bool allow_asteroids) {
    (void)target;

    if (!panel.get_visible()) {
        pressed_target_ = nullptr;
        return nullptr;
    }

    rows_.clear();
    for (ship* candidate : ships) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        const bool locking = player != nullptr && player->is_locking(candidate);
        const bool locked = player != nullptr && player->is_locked(candidate);
        rows_.push_back(row {
            candidate,
            units_to_km(Vector3Distance(player_position, candidate->aim_point())),
            locking,
            locked,
            is_lockable(*candidate, player),
            player ? player->lock_progress(candidate) : 0.0f
        });
    }
    for (asteroid_rock* candidate : asteroids) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        const bool locking = player != nullptr && player->is_locking(candidate);
        const bool locked = player != nullptr && player->is_locked(candidate);
        rows_.push_back(row {
            candidate,
            units_to_km(Vector3Distance(player_position, candidate->aim_point())),
            locking,
            locked,
            is_lockable(*candidate, player)
                || (allow_asteroids && !candidate->destroyed()),
            player ? player->lock_progress(candidate) : 0.0f
        });
    }
    std::sort(rows_.begin(), rows_.end(),
              [](const row& a, const row& b) { return a.km < b.km; });

    int desired_height = kRowsTop + static_cast<int>(rows_.size()) * kRowHeight + 8;
    desired_height = std::min(std::max(desired_height, kPanelHeightMin),
                              kPanelHeightMax);
    if (desired_height != panel.height()) {
        panel.set_size(kPanelWidth, desired_height);
    }

    panel.clamp_inside_screen();
    panel.update_input();
    if (panel.take_close_request()) {
        close_requested_ = true;
        panel.set_visible(false);
        pressed_target_ = nullptr;
        return nullptr;
    }

    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        const int pressed = row_at(int(mouse.x), int(mouse.y));
        pressed_target_ = pressed >= 0 ? rows_[pressed].target : nullptr;
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        targetable* pressed = pressed_target_;
        pressed_target_ = nullptr;

        const int released = row_at(int(mouse.x), int(mouse.y));
        if (pressed && released >= 0 && rows_[released].target == pressed
            && rows_[released].can_lock) {
            return pressed;
        }
    }

    return nullptr;
}

void target_list::draw(const targetable* target) {
    if (!panel.get_visible()) {
        return;
    }

    panel.draw();

    const int x = panel.x();
    const int y = panel.y();
    const int right = x + kPanelWidth - kPadding;
    const Vector2 mouse = GetMousePosition();

    BeginScissorMode(x + 1, y + kHeaderOffset - 2,
                     kPanelWidth - 2, panel.height() - kHeaderOffset + 1);

    DrawText("TARGET", x + kPadding + 8, y + kHeaderOffset, 10, kMuted);
    DrawText("TYPE", x + kTypeColumn, y + kHeaderOffset, 10, kMuted);
    DrawText("LOCK", x + kStatusColumn, y + kHeaderOffset, 10, kMuted);
    DrawText("DIST", right - MeasureText("DIST", 10), y + kHeaderOffset, 10, kMuted);

    if (rows_.empty()) {
        DrawText("NO TARGETS", x + kPadding, y + kRowsTop + 4, 12, kMuted);
        EndScissorMode();
        return;
    }

    const int rows_fit = visible_rows(panel.height());
    for (size_t i = 0; i < rows_.size() && static_cast<int>(i) < rows_fit; i++) {
        const int row_y = y + kRowsTop + static_cast<int>(i) * kRowHeight;
        const bool selected = rows_[i].target == target;
        const bool hovered = mouse.x >= float(x + 1) && mouse.x <= float(x + kPanelWidth - 2)
            && mouse.y >= float(row_y) && mouse.y < float(row_y + kRowHeight);

        if (selected) {
            DrawRectangle(x + 1, row_y, kPanelWidth - 2, kRowHeight, kRowSelected);
            DrawRectangle(x + 1, row_y, 2, kRowHeight, kAccent);
        } else if (hovered) {
            DrawRectangle(x + 1, row_y, kPanelWidth - 2, kRowHeight, kRowHover);
        }

        const targetable* row_target = rows_[i].target;
        const bool asteroid = row_target->kind() == target_kind::asteroid;
        Color name_color = selected
            ? WHITE
            : relation_color(row_target->relation());
        if (!selected && asteroid && !rows_[i].can_lock) {
            name_color = kMuted;
        }
        if (!asteroid) {
            const ship* ship_target = static_cast<const ship*>(row_target);
            const ship_class_def& cls = ship_target->ship_class();
            draw_ship_glyph(
                { float(x + kPadding + 7), float(row_y) + kRowHeight * 0.5f - 1.0f },
                cls.size, 0.85f, name_color);
        } else {
            const asteroid_rock* rock =
                static_cast<const asteroid_rock*>(row_target);
            const Color ore_color = rock->ore == ore_kind::iron
                ? Color { 204, 160, 112, 255 }
                : Color { 140, 204, 255, 255 };
            const Color icon_color = selected
                ? WHITE
                : (rows_[i].can_lock ? ore_color : kMuted);
            draw_asteroid_glyph(
                { float(x + kPadding + 7), float(row_y) + kRowHeight * 0.5f - 1.0f },
                0.85f, icon_color);
        }
        const int name_x = x + kPadding + 18 + (selected ? 2 : 0);
        const int name_width = x + kTypeColumn - kColumnGap - name_x;
        draw_ellipsized(row_target->target_name(), name_x, row_y + 3, 12,
                        name_width, name_color);
        const int type_width =
            x + kStatusColumn - kColumnGap - (x + kTypeColumn);
        draw_ellipsized(row_target->target_type(), x + kTypeColumn,
                        row_y + 4, 10, type_width, kMuted);

        if (rows_[i].locking || rows_[i].locked) {
            lock_badge::draw(
                { float(x + kStatusColumn + 6),
                  float(row_y) + kRowHeight * 0.5f - 1.0f },
                5.5f, rows_[i].progress, rows_[i].locked, kAccent);
        }

        char distance[32];
        format_distance(distance, sizeof(distance), rows_[i].km);
        DrawText(distance,
                 right - MeasureText(distance, 12), row_y + 3, 12,
                 selected ? kAccent : kMuted);
    }

    EndScissorMode();
}
