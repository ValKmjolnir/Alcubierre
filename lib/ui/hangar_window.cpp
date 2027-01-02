#include "ui/hangar_window.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "combat/weapon_def.hpp"
#include "drone/drone.hpp"
#include "scenes/grid_def.hpp"
#include "ship/player_fleet.hpp"
#include "skills/skill.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_storage.hpp"
#include "ui/close_button.hpp"
#include "ui/ship_glyph.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 560.0f;
constexpr float kPanelHeight = 520.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kRowHeight = 20.0f;
constexpr float kButtonHeight = 40.0f;
constexpr float kHeaderHeight = 58.0f;
constexpr float kColumnHeaderHeight = 18.0f;
constexpr float kColumnGap = 10.0f;
constexpr float kSlotColumnRatio = 0.42f;

const Color kBackground { 10, 14, 20, 230 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kShadow { 0, 0, 0, 110 };

std::string uppercase(const char* text) {
    std::string out;
    if (!text) {
        return out;
    }
    for (const char* p = text; *p; ++p) {
        out += static_cast<char>(toupper(static_cast<unsigned char>(*p)));
    }
    return out;
}

const char* ship_size_label(ship_size size) {
    switch (size) {
    case ship_size::capsule: return "CAPSULE";
    case ship_size::frigate: return "FRIGATE";
    case ship_size::destroyer: return "DESTROYER";
    case ship_size::cruiser: return "CRUISER";
    case ship_size::battlecruiser: return "BATTLECRUISER";
    case ship_size::battleship: return "BATTLESHIP";
    case ship_size::carrier: return "CARRIER";
    case ship_size::dreadnought: return "DREADNOUGHT";
    case ship_size::supercarrier: return "SUPERCARRIER";
    case ship_size::titan: return "TITAN";
    }
    return "TITAN";
}

const char* weapon_size_label(weapon_size size) {
    switch (size) {
    case weapon_size::small: return "SMALL";
    case weapon_size::medium: return "MEDIUM";
    case weapon_size::large: return "LARGE";
    case weapon_size::capital: return "CAPITAL";
    }
    return "SMALL";
}

int fitting_weapon_candidates(weapon_size slot_size,
                              const weapon_def** out, int capacity) {
    const weapon_def* catalog = weapon_catalog();
    const int count = weapon_catalog_size();
    int written = 0;
    for (int i = 0; i < count && written < capacity; i++) {
        if (weapon_fits(slot_size, catalog[i].size)) {
            out[written++] = &catalog[i];
        }
    }
    return written;
}

std::string equipped_weapon_id(const player_ship_state& state, int slot) {
    if (slot < 0 || slot >= static_cast<int>(state.weapons.size())) {
        return {};
    }
    return state.weapons[slot];
}

int bay_drone_defs(const player_ship_state& state,
                   const drone_def** out, int capacity) {
    const drone_def* defs = drone_definitions();
    const int count = drone_definition_count();
    int written = 0;
    for (int i = 0; i < count && written < capacity; i++) {
        if (player_fleet_drone_count(state, defs[i].id) > 0) {
            out[written++] = &defs[i];
        }
    }
    return written;
}

}

void hangar_window::open(const Rectangle& avoid) {
    visible_ = true;
    fitting_ = false;
    drone_page_ = false;
    dragging_ = false;
    selected_ = 0;
    selected_slot_ = 0;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void hangar_window::close() {
    visible_ = false;
    fitting_ = false;
    drone_page_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool hangar_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

hangar_window::layout hangar_window::compute_layout(const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());

    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float left = float(ui_window_left_limit()) + margin;
    const float available = avoid.x - gap - left;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)), screen_height - 2.0f * margin),
        float(ui_scaled(160, s)));

    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
    });
}

hangar_window::layout hangar_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.column_header_height = ui_scaled(int(kColumnHeaderHeight), s);
    l.row_height = ui_scaled(int(kRowHeight), s, 10);

    l.close = close_button_rect(l.panel);

    const int padding = ui_scaled(int(kPadding), s);
    const int button_height = ui_scaled(int(kButtonHeight), s);
    if (fitting_) {
        const int button_gap = ui_scaled(8, s, 4);
        const float half_width =
            (l.panel.width - 2.0f * padding - button_gap) * 0.5f;
        const float button_y =
            l.panel.y + l.panel.height - padding - button_height;
        l.button = {
            l.panel.x + padding,
            button_y,
            half_width,
            float(button_height)
        };
        l.button2 = {
            l.panel.x + padding + half_width + button_gap,
            button_y,
            half_width,
            float(button_height)
        };
    }

    const int content_x = int(l.panel.x) + padding;
    const int content_width = int(l.panel.width) - 2 * padding;
    l.rows_top = int(l.panel.y) + l.header_height + ui_scaled(8, s)
        + (fitting_ ? l.column_header_height : 0);
    const int rows_bottom = fitting_
        ? int(l.button.y) - ui_scaled(10, s)
        : int(l.panel.y + l.panel.height) - padding;
    l.rows_visible = std::max(
        (rows_bottom - l.rows_top) / l.row_height, 0);
    const float rows_height = float(l.rows_visible * l.row_height);

    if (fitting_) {
        const int col_gap = ui_scaled(int(kColumnGap), s);
        const int slots_width = int(float(content_width - col_gap)
                                    * kSlotColumnRatio);
        l.slots_area = {
            float(content_x), float(l.rows_top),
            float(slots_width), rows_height
        };
        l.weapons_area = {
            float(content_x + slots_width + col_gap), float(l.rows_top),
            float(content_width - slots_width - col_gap), rows_height
        };
    } else {
        l.slots_area = {
            float(content_x), float(l.rows_top),
            float(content_width), rows_height
        };
    }
    return l;
}

int hangar_window::row_at(const Rectangle& area, const layout& l,
                          Vector2 mouse, int row_count) const {
    if (mouse.x < area.x || mouse.x > area.x + area.width) {
        return -1;
    }
    if (mouse.y < float(l.rows_top)) {
        return -1;
    }
    const int index = int(mouse.y - float(l.rows_top)) / l.row_height;
    if (index < 0 || index >= row_count || index >= l.rows_visible) {
        return -1;
    }
    return index;
}

hangar_window_result hangar_window::update(const player_fleet& fleet,
                                           const station_storage& storage,
                                           const skill_state& skills,
                                           scene_id station,
                                           const Rectangle& avoid) {
    hangar_window_result result;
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
    const player_ship_state* active_state =
        fleet.has_active() ? &fleet.active() : nullptr;
    const ship_class_def* cls = active_state
        ? find_ship_class(active_state->class_id.c_str())
        : nullptr;
    const int slot_count = (fitting_ && cls)
        ? static_cast<int>(cls->hardpoints.size())
        : 0;
    if (slot_count > 0) {
        selected_slot_ = std::clamp(selected_slot_, 0, slot_count - 1);
    }

    const weapon_def* candidates[64];
    int weapon_count = 0;
    if (slot_count > 0) {
        weapon_count = fitting_weapon_candidates(
            cls->hardpoints[selected_slot_].size, candidates, 64);
    }
    const int weapon_rows = slot_count > 0 ? 1 + weapon_count : 0;
    const int ship_rows = fitting_ ? 0 : fleet.size();
    const drone_def* bay_defs[32];
    int bay_def_count = 0;
    if (fitting_ && drone_page_ && active_state) {
        bay_def_count = bay_drone_defs(*active_state, bay_defs, 32);
    }
    const int drone_station_count =
        (fitting_ && drone_page_) ? drone_definition_count() : 0;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = {
                mouse.x - rect_.x,
                mouse.y - rect_.y
            };
        } else if (fitting_ && CheckCollisionPointRec(mouse, l.button)) {
            pressed_kind_ = press_kind::button;
        } else if (fitting_ && CheckCollisionPointRec(mouse, l.button2)) {
            pressed_kind_ = press_kind::button2;
        } else if (drone_page_) {
            const int bay_row = row_at(
                l.slots_area, l, mouse, bay_def_count);
            const int station_row = row_at(
                l.weapons_area, l, mouse, drone_station_count);
            if (bay_row >= 0) {
                pressed_kind_ = press_kind::drone_bay_row;
                pressed_index_ = bay_row;
            } else if (station_row >= 0) {
                pressed_kind_ = press_kind::drone_station_row;
                pressed_index_ = station_row;
            }
        } else if (!fitting_) {
            const int row = row_at(l.slots_area, l, mouse, ship_rows);
            if (row >= 0) {
                pressed_kind_ = press_kind::ship_row;
                pressed_index_ = row;
            }
        } else {
            const int slot_row = row_at(l.slots_area, l, mouse, slot_count);
            const int weapon_row = row_at(l.weapons_area, l, mouse, weapon_rows);
            if (slot_row >= 0) {
                pressed_kind_ = press_kind::slot_row;
                pressed_index_ = slot_row;
            } else if (weapon_row >= 0) {
                pressed_kind_ = press_kind::weapon_row;
                pressed_index_ = weapon_row;
            }
        }
    }

    if (dragging_) {
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            dragging_ = false;
            pressed_kind_ = press_kind::none;
            pressed_index_ = -1;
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

    const press_kind pressed_kind = pressed_kind_;
    const int pressed_index = pressed_index_;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;

    if (pressed_kind == press_kind::close
        && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }

    if (pressed_kind == press_kind::button && fitting_
        && CheckCollisionPointRec(mouse, l.button)) {
        if (drone_page_) {
            drone_page_ = false;
        } else {
            fitting_ = false;
            selected_slot_ = 0;
        }
        return result;
    }

    if (pressed_kind == press_kind::button2 && fitting_
        && CheckCollisionPointRec(mouse, l.button2)) {
        if (drone_page_) {
            drone_page_ = false;
            fitting_ = false;
            selected_slot_ = 0;
        } else {
            drone_page_ = true;
        }
        return result;
    }

    if (drone_page_) {
        if (pressed_kind == press_kind::drone_bay_row
            && row_at(l.slots_area, l, mouse, bay_def_count)
                == pressed_index
            && pressed_index >= 0 && pressed_index < bay_def_count) {
            result.action = hangar_window_action::unload_drone;
            result.drone_id = bay_defs[pressed_index]->id;
        } else if (pressed_kind == press_kind::drone_station_row
                   && row_at(l.weapons_area, l, mouse, drone_station_count)
                       == pressed_index
                   && pressed_index >= 0
                   && pressed_index < drone_station_count) {
            const drone_def& def = drone_definitions()[pressed_index];
            if (active_state
                && storage.cargo_count(station, def.id) > 0
                && player_fleet_can_add_drone(*active_state, def.id)) {
                result.action = hangar_window_action::load_drone;
                result.drone_id = def.id;
            }
        }
        return result;
    }

    if (pressed_kind == press_kind::ship_row
        && row_at(l.slots_area, l, mouse, ship_rows) == pressed_index) {
        if (pressed_index < 0 || pressed_index >= fleet.size()
            || fleet.at(pressed_index).station != station) {
            return result;
        }
        const ship_class_def* entry_class = find_ship_class(
            fleet.at(pressed_index).class_id.c_str());
        if (!entry_class || !ship_can_be_piloted(skills, *entry_class)) {
            return result;
        }
        selected_ = pressed_index;
        selected_slot_ = 0;
        fitting_ = true;
        if (pressed_index != fleet.active_index()) {
            result.action = hangar_window_action::select_ship;
            result.ship_index = pressed_index;
        }
        return result;
    }

    if (pressed_kind == press_kind::slot_row
        && row_at(l.slots_area, l, mouse, slot_count) == pressed_index) {
        selected_slot_ = pressed_index;
        return result;
    }

    if (pressed_kind == press_kind::weapon_row
        && row_at(l.weapons_area, l, mouse, weapon_rows) == pressed_index) {
        result.slot_index = selected_slot_;
        if (pressed_index == 0) {
            result.action = hangar_window_action::clear_slot;
        } else {
            const weapon_def* candidate = candidates[pressed_index - 1];
            const std::string current_id = active_state
                ? equipped_weapon_id(*active_state, selected_slot_)
                : std::string();
            const bool owned =
                storage.cargo_count(station, candidate->id) > 0;
            if (owned || current_id == candidate->id) {
                result.action = hangar_window_action::fit_weapon;
                result.weapon_id = candidate->id;
            }
        }
    }
    return result;
}

void hangar_window::draw(const player_fleet& fleet,
                         const station_storage& storage,
                         const skill_state& skills,
                         scene_id station,
                         const Rectangle& avoid) const {
    if (!visible_) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    (void)avoid;
    const layout l = layout_for(rect_);
    const int padding = ui_scaled(int(kPadding), s);
    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int column_font = ui_scaled(10, s, 8);

    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    const player_ship_state* active_state =
        fleet.has_active() ? &fleet.active() : nullptr;
    const ship_class_def* cls = active_state
        ? find_ship_class(active_state->class_id.c_str())
        : nullptr;

    const char* title = fitting_
        ? (drone_page_ ? "DRONE BAY" : "FITTING")
        : "SHIP HANGAR";
    DrawText(title, x + padding, y + ui_scaled(10, s), title_font, kTextBright);
    std::string subtitle;
    if (fitting_ && active_state) {
        subtitle = cls ? uppercase(cls->name)
                       : uppercase(active_state->class_id.c_str());
        if (drone_page_) {
            subtitle += "  DRONE BAY";
        } else if (cls) {
            subtitle += "  ";
            subtitle += ship_size_label(cls->size);
            subtitle += "  ";
            char slot_label[32];
            const int selected_slot = std::clamp(
                selected_slot_, 0,
                std::max(static_cast<int>(cls->hardpoints.size()) - 1, 0));
            snprintf(slot_label, sizeof(slot_label), "SLOT %02d %s",
                     selected_slot + 1,
                     weapon_size_label(
                         cls->hardpoints[selected_slot].size));
            subtitle += slot_label;
        }
    } else {
        subtitle = "SELECT A SHIP TO VIEW ITS FITTING";
    }
    DrawText(subtitle.c_str(), x + padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);

    const Vector2 mouse = GetMousePosition();
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));
    if (!fitting_) {
        const int rows = std::min(fleet.size(), l.rows_visible);
        for (int i = 0; i < rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const player_ship_state& entry = fleet.at(i);
            const ship_class_def* entry_class =
                find_ship_class(entry.class_id.c_str());
            const bool parked_here = entry.station == station;
            const bool active = i == fleet.active_index();
            const bool can_pilot = !entry_class
                || ship_can_be_piloted(skills, *entry_class);
            const bool hovered = parked_here && can_pilot
                && CheckCollisionPointRec(
                    mouse, { l.slots_area.x, float(row_y),
                             l.slots_area.width, float(l.row_height) });

            if (active) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowActive);
                DrawRectangle(x + 1, row_y, 2, l.row_height, kAccent);
            } else if (hovered) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowHover);
            }

            const std::string name = entry_class
                ? uppercase(entry_class->name)
                : uppercase(entry.class_id.c_str());
            const bool usable = parked_here && can_pilot;
            const Color name_color = active
                ? WHITE
                : (usable ? kText : kMuted);
            if (entry_class) {
                draw_ship_glyph(
                    { float(x + padding + 6),
                      float(row_y) + l.row_height * 0.5f },
                    entry_class->size, 0.85f,
                    active ? kAccent : (usable ? kText : kMuted));
            }
            DrawText(name.c_str(), x + padding + 24,
                     row_y + (l.row_height - row_font) / 2,
                     row_font, name_color);

            char right_text[96];
            if (parked_here) {
                const int req = entry_class && !can_pilot
                    ? ship_piloting_skill_for_size(entry_class->size)
                    : -1;
                const skill_def* req_def = req >= 0
                        && req < skill_definition_count()
                    ? &skill_definitions()[req]
                    : nullptr;
                if (req_def) {
                    snprintf(right_text, sizeof(right_text),
                             "REQUIRES %s LV 1", req_def->name);
                } else {
                    snprintf(right_text, sizeof(right_text), "%s",
                             entry_class
                                 ? ship_size_label(entry_class->size)
                                 : "");
                }
            } else {
                snprintf(right_text, sizeof(right_text), "AT %s",
                         grid_def_for(entry.station).system);
            }
            const int right_width = MeasureText(right_text, small_font);
            DrawText(right_text,
                     x + width - padding - right_width,
                     row_y + (l.row_height - small_font) / 2,
                     small_font, kMuted);
        }
    } else if (cls && drone_page_) {
        const int column_y = y + l.header_height + ui_scaled(4, s);
        char bay_header[64];
        snprintf(bay_header, sizeof(bay_header), "BAY %.0f / %.0f m3",
                 player_fleet_drone_bay_used(*active_state), cls->drone_bay);
        DrawText(bay_header, int(l.slots_area.x), column_y,
                 column_font, kAccent);
        DrawText("STATION", int(l.weapons_area.x), column_y,
                 column_font, kAccent);
        const int divider_x =
            int(l.weapons_area.x) - ui_scaled(int(kColumnGap), s) / 2;
        DrawRectangle(divider_x, y + l.header_height + ui_scaled(4, s),
                      1, l.rows_top - y - l.header_height
                          + l.rows_visible * l.row_height - ui_scaled(6, s),
                      kDivider);

        const drone_def* bay_defs[32];
        const int bay_count = bay_drone_defs(*active_state, bay_defs, 32);
        const int bay_rows = std::min(bay_count, l.rows_visible);
        for (int i = 0; i < bay_rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const bool hovered = CheckCollisionPointRec(
                mouse, { l.slots_area.x, float(row_y),
                         l.slots_area.width, float(l.row_height) });
            if (hovered) {
                DrawRectangleRec({ l.slots_area.x, float(row_y),
                                   l.slots_area.width, float(l.row_height) },
                                 kRowHover);
            } else if (i % 2 == 0) {
                DrawRectangleRec({ l.slots_area.x, float(row_y),
                                   l.slots_area.width, float(l.row_height) },
                                 kRowStripe);
            }
            const drone_def& def = *bay_defs[i];
            DrawText(def.name, int(l.slots_area.x) + ui_scaled(8, s),
                     row_y + (l.row_height - row_font) / 2,
                     row_font, kText);
            char count_text[16];
            snprintf(count_text, sizeof(count_text), "x%d",
                     player_fleet_drone_count(*active_state, def.id));
            const int count_width = MeasureText(count_text, small_font);
            DrawText(count_text,
                     int(l.slots_area.x + l.slots_area.width)
                         - ui_scaled(8, s) - count_width,
                     row_y + (l.row_height - small_font) / 2,
                     small_font, kAccentMuted);
        }
        if (bay_count == 0 && l.rows_visible > 0) {
            DrawText("BAY EMPTY", int(l.slots_area.x) + ui_scaled(8, s),
                     l.rows_top + (l.row_height - small_font) / 2,
                     small_font, kMuted);
        }

        const drone_def* defs = drone_definitions();
        const int def_count = drone_definition_count();
        const int station_rows = std::min(def_count, l.rows_visible);
        for (int i = 0; i < station_rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const drone_def& def = defs[i];
            const int owned = storage.cargo_count(station, def.id);
            const bool can_load =
                owned > 0
                && player_fleet_can_add_drone(*active_state, def.id);
            const bool hovered = CheckCollisionPointRec(
                mouse, { l.weapons_area.x, float(row_y),
                         l.weapons_area.width, float(l.row_height) });
            if (hovered && can_load) {
                DrawRectangleRec({ l.weapons_area.x, float(row_y),
                                   l.weapons_area.width, float(l.row_height) },
                                 kRowHover);
            } else if (i % 2 == 0) {
                DrawRectangleRec({ l.weapons_area.x, float(row_y),
                                   l.weapons_area.width, float(l.row_height) },
                                 kRowStripe);
            }
            DrawText(def.name, int(l.weapons_area.x) + ui_scaled(8, s),
                     row_y + (l.row_height - row_font) / 2,
                     row_font, can_load ? kText : kMuted);
            char owned_text[16];
            snprintf(owned_text, sizeof(owned_text), "x%d", owned);
            const int owned_width = MeasureText(owned_text, small_font);
            DrawText(owned_text,
                     int(l.weapons_area.x + l.weapons_area.width)
                         - ui_scaled(8, s) - owned_width,
                     row_y + (l.row_height - small_font) / 2,
                     small_font, owned > 0 ? kAccentMuted : kMuted);
        }
    } else if (cls) {
        const int slot_count = static_cast<int>(cls->hardpoints.size());
        const int slot = std::clamp(selected_slot_, 0, std::max(slot_count - 1, 0));
        const int column_y = y + l.header_height + ui_scaled(4, s);
        DrawText("SLOTS", int(l.slots_area.x), column_y, column_font, kAccent);
        DrawText("MODULES", int(l.weapons_area.x), column_y,
                 column_font, kAccent);

        const int divider_x = int(l.weapons_area.x) - ui_scaled(int(kColumnGap), s) / 2;
        DrawRectangle(divider_x, y + l.header_height + ui_scaled(4, s),
                      1, l.rows_top - y - l.header_height
                          + l.rows_visible * l.row_height - ui_scaled(6, s),
                      kDivider);

        const int slot_rows = std::min(slot_count, l.rows_visible);
        for (int i = 0; i < slot_rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const bool is_selected = i == slot;
            const bool hovered = CheckCollisionPointRec(
                mouse, { l.slots_area.x, float(row_y),
                         l.slots_area.width, float(l.row_height) });
            if (is_selected) {
                DrawRectangleRec({ l.slots_area.x, float(row_y),
                                   l.slots_area.width, float(l.row_height) },
                                 kRowActive);
                DrawRectangle(int(l.slots_area.x), row_y, 2, l.row_height, kAccent);
            } else if (hovered) {
                DrawRectangleRec({ l.slots_area.x, float(row_y),
                                   l.slots_area.width, float(l.row_height) },
                                 kRowHover);
            } else if (i % 2 == 0) {
                DrawRectangleRec({ l.slots_area.x, float(row_y),
                                   l.slots_area.width, float(l.row_height) },
                                 kRowStripe);
            }

            char slot_text[32];
            snprintf(slot_text, sizeof(slot_text), "%02d  %s", i + 1,
                     weapon_size_label(cls->hardpoints[i].size));
            const std::string fitted = equipped_weapon_id(*active_state, i);
            const bool has_weapon = !fitted.empty()
                && find_weapon(fitted.c_str()) != nullptr;
            DrawText(slot_text, int(l.slots_area.x) + ui_scaled(8, s),
                     row_y + (l.row_height - small_font) / 2,
                     small_font,
                     is_selected ? kTextBright : (has_weapon ? kText : kMuted));
            if (has_weapon) {
                const int dot = ui_scaled(6, s, 4);
                DrawRectangle(
                    int(l.slots_area.x + l.slots_area.width) - dot
                        - ui_scaled(8, s),
                    row_y + (l.row_height - dot) / 2, dot, dot, kAccent);
            }
        }

        const weapon_def* candidates[64];
        const int weapon_count = slot_count > 0
            ? fitting_weapon_candidates(
                  cls->hardpoints[slot].size, candidates, 64)
            : 0;
        const int weapon_rows = slot_count > 0 ? 1 + weapon_count : 0;
        const std::string current_id = equipped_weapon_id(*active_state, slot);
        const int visible_weapon_rows = std::min(weapon_rows, l.rows_visible);
        for (int i = 0; i < visible_weapon_rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const bool hovered = CheckCollisionPointRec(
                mouse, { l.weapons_area.x, float(row_y),
                         l.weapons_area.width, float(l.row_height) });
            const char* weapon_name = i == 0
                ? "REMOVE MODULE"
                : candidates[i - 1]->name;
            const char* weapon_id = i == 0 ? nullptr : candidates[i - 1]->id;
            bool equipped = false;
            if (i == 0) {
                equipped = current_id.empty()
                    || find_weapon(current_id.c_str()) == nullptr;
            } else {
                equipped = current_id == weapon_id;
            }

            if (equipped) {
                DrawRectangleRec({ l.weapons_area.x, float(row_y),
                                   l.weapons_area.width, float(l.row_height) },
                                 kRowActive);
                DrawRectangle(int(l.weapons_area.x), row_y, 2, l.row_height, kAccent);
            } else if (hovered) {
                DrawRectangleRec({ l.weapons_area.x, float(row_y),
                                   l.weapons_area.width, float(l.row_height) },
                                 kRowHover);
            } else if (i % 2 == 0) {
                DrawRectangleRec({ l.weapons_area.x, float(row_y),
                                   l.weapons_area.width, float(l.row_height) },
                                 kRowStripe);
            }

            const int owned = weapon_id
                ? storage.cargo_count(station, weapon_id)
                : 0;
            const bool available = i == 0 || equipped || owned > 0;
            DrawText(weapon_name, int(l.weapons_area.x) + ui_scaled(8, s),
                     row_y + (l.row_height - row_font) / 2,
                     row_font,
                     equipped ? WHITE
                              : (i == 0 ? kAccentMuted
                                        : (available ? kText : kMuted)));
            if (weapon_id) {
                char owned_text[16];
                snprintf(owned_text, sizeof(owned_text), "x%d", owned);
                const int owned_width = MeasureText(owned_text, small_font);
                DrawText(owned_text,
                         int(l.weapons_area.x + l.weapons_area.width)
                             - ui_scaled(8, s) - owned_width,
                         row_y + (l.row_height - small_font) / 2,
                         small_font,
                         owned > 0 ? kAccentMuted : kMuted);
            }
        }
    }

    if (!fitting_) {
        return;
    }
    const int button_font = ui_scaled(14, s, 10);
    auto draw_bottom = [&](const Rectangle& rect, const char* label) {
        const bool hovered = CheckCollisionPointRec(mouse, rect);
        DrawRectangleRec(rect, hovered ? kButtonHover : kButton);
        DrawRectangleLinesEx(rect, 1.0f, hovered ? kAccent : kBorder);
        const int label_width = MeasureText(label, button_font);
        DrawText(label,
                 int(rect.x + (rect.width - label_width) * 0.5f),
                 int(rect.y + (rect.height - button_font) * 0.5f),
                 button_font,
                 hovered ? WHITE : kTextBright);
    };
    draw_bottom(l.button, drone_page_ ? "FITTING" : "BACK");
    draw_bottom(l.button2, drone_page_ ? "SHIP LIST" : "DRONE BAY");
}
