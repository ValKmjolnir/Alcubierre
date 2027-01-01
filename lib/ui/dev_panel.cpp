#include "ui/dev_panel.hpp"

#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "clone/clone.hpp"
#include "economy/economy.hpp"
#include "economy/market.hpp"
#include "reputation/reputation.hpp"
#include "scenes/game_scene.hpp"
#include "scenes/grid_def.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship.hpp"
#include "ship/station_storage.hpp"
#include "skills/skill.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 760.0f;
constexpr float kPanelHeight = 620.0f;
constexpr float kMargin = 20.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 56.0f;
constexpr float kTabHeight = 30.0f;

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
const Color kDanger { 255, 106, 90, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };
const Color kShadow { 0, 0, 0, 110 };

const scene_id kSceneList[] = {
    scene_id::fleet,
    scene_id::station,
    scene_id::gate,
    scene_id::belt,
    scene_id::cygnus_gate,
    scene_id::cygnus_relay,
    scene_id::cygnus_shoal,
    scene_id::cygnus_periapsis,
    scene_id::cygnus_picket,
    scene_id::kepler_relic,
    scene_id::cygnus_data,
    scene_id::cygnus_combat,
    scene_id::kepler_patrol,
    scene_id::cygnus_cache,
};

constexpr int kSceneCount = int(sizeof(kSceneList) / sizeof(kSceneList[0]));

const int kStandingPresets[] = { -50, 0, 10, 50 };

struct content_box {
    float s = 1.0f;
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
};

struct list_box {
    int top = 0;
    int bottom = 0;
    int row_height = 22;
    int rows_visible = 1;
};

struct world_geom {
    int info_y = 0;
    list_box list;
    Rectangle enter {};
    Rectangle reset {};
    Rectangle dock_kepler {};
    Rectangle dock_cygnus {};
    Rectangle save {};
    Rectangle econ[4] {};
    Rectangle sim[2] {};
    Rectangle spawn_friendly {};
    Rectangle spawn_hostile {};
};

struct rep_geom {
    int row_top = 0;
    int row_height = 0;
    Rectangle presets[3][4] {};
};

struct resources_geom {
    int aurels_y = 0;
    Rectangle aurels_buttons[4] {};
    int station_y = 0;
    Rectangle station_buttons[2] {};
    list_box list;
    Rectangle item_buttons[6] {};
    int drone_y = 0;
    Rectangle drone_buttons[2] {};
    int skill_y = 0;
    Rectangle skill_prev {};
    Rectangle skill_next {};
    Rectangle skill_buttons[5] {};
};

struct clone_geom {
    int info_y = 0;
    list_box list;
    Rectangle give {};
    Rectangle install {};
    Rectangle remove {};
    Rectangle update_home {};
    int ship_y = 0;
    Rectangle damage {};
    Rectangle kill {};
    Rectangle repair {};
    Rectangle respawn {};
};

struct target_geom {
    int info_y = 0;
    list_box list;
    Rectangle clear {};
    Rectangle kill {};
};

content_box content_box_for(const Rectangle& panel) {
    const float s = ui_metrics_current().hud_scale;
    const int padding = ui_scaled(int(kPadding), s);
    const int header = ui_scaled(int(kHeaderHeight), s);
    const int tabs = ui_scaled(int(kTabHeight), s);
    content_box b;
    b.s = s;
    b.left = int(panel.x) + padding;
    b.right = int(panel.x + panel.width) - padding;
    b.top = int(panel.y) + header + tabs + padding;
    b.bottom = int(panel.y + panel.height) - padding;
    return b;
}

list_box make_list(int top, int bottom, float s) {
    list_box out;
    out.top = top;
    out.bottom = std::max(bottom, top + 1);
    out.row_height = ui_scaled(22, s, 14);
    out.rows_visible = std::max((out.bottom - out.top) / out.row_height, 1);
    return out;
}

int list_row_at(const list_box& list, const content_box& b, Vector2 mouse,
                int scroll, int count) {
    if (mouse.x < float(b.left) || mouse.x > float(b.right)
        || mouse.y < float(list.top) || mouse.y >= float(list.bottom)) {
        return -1;
    }
    const int visible = int(mouse.y - float(list.top)) / list.row_height;
    if (visible < 0 || visible >= list.rows_visible) {
        return -1;
    }
    const int index = scroll + visible;
    return index >= 0 && index < count ? index : -1;
}

void clamp_scroll(int& scroll, int count, int rows_visible) {
    scroll = std::clamp(scroll, 0, std::max(count - rows_visible, 0));
}

void scroll_by_wheel(int& scroll, int count, int rows_visible) {
    const float wheel = GetMouseWheelMove();
    if (wheel > 0.0f) {
        scroll--;
    } else if (wheel < 0.0f) {
        scroll++;
    }
    clamp_scroll(scroll, count, rows_visible);
}

void draw_button(const Rectangle& rect, const char* label, bool enabled,
                 bool hovered, int font_size, bool active = false) {
    if (enabled && (hovered || active)) {
        DrawRectangleRec(rect, kButtonHover);
    } else {
        DrawRectangleRec(rect, enabled ? kButton : kButtonDisabled);
    }
    DrawRectangleLinesEx(rect, 1.0f,
                         enabled && (hovered || active) ? kAccent : kBorder);
    const int width = MeasureText(label, font_size);
    if (width > int(rect.width) - 4) {
        DrawText(label, int(rect.x) + 2,
                 int(rect.y + (rect.height - font_size) * 0.5f),
                 font_size,
                 enabled ? (hovered ? WHITE : kTextBright) : kMuted);
        return;
    }
    DrawText(label,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font_size) * 0.5f),
             font_size,
             enabled ? (hovered || active ? WHITE : kTextBright) : kMuted);
}

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

void draw_scrollbar(const content_box& b, const list_box& list, int count,
                    int scroll) {
    if (count <= list.rows_visible || list.rows_visible <= 0) {
        return;
    }
    const int track_x = b.right - 3;
    const int track_height = list.rows_visible * list.row_height;
    DrawRectangle(track_x, list.top, 2, track_height, kTrack);
    const int thumb_height =
        std::max(8, track_height * list.rows_visible / count);
    const int max_scroll = std::max(count - list.rows_visible, 1);
    const int thumb_y =
        list.top + (track_height - thumb_height) * scroll / max_scroll;
    DrawRectangle(track_x, thumb_y, 2, thumb_height, kThumb);
}

std::string scene_label(scene_id id) {
    const grid_def& def = grid_def_for(id);
    return std::string(def.region) + " / " + def.system + " / " + def.site;
}

std::string station_label(scene_id id) {
    const grid_def& def = grid_def_for(id);
    return std::string(def.system) + " " + def.site;
}

const char* faction_state_text(const reputation_state& state,
                               faction_id id) {
    if (reputation_is_hostile(state, id)) {
        return "HOSTILE";
    }
    if (reputation_refuses_service(state, id)) {
        return "REFUSES SERVICE";
    }
    if (reputation_is_friendly(state, id)) {
        return "FRIENDLY";
    }
    return "NEUTRAL";
}

const char* nav_mode_text(nav_mode mode) {
    switch (mode) {
    case nav_mode::idle: return "IDLE";
    case nav_mode::fly_to: return "FLY_TO";
    case nav_mode::approach: return "APPROACH";
    case nav_mode::orbit: return "ORBIT";
    case nav_mode::keep_range: return "KEEP_RANGE";
    }
    return "?";
}

const char* targetable_name(const targetable* target) {
    if (!target) {
        return "--";
    }
    return target->target_name();
}

world_geom world_geometry(const content_box& b) {
    const float s = b.s;
    world_geom g;
    g.info_y = b.top;
    g.list = make_list(b.top + ui_scaled(44, s), b.bottom - ui_scaled(108, s),
                       s);
    const int gap = ui_scaled(4, s, 2);
    const int by = g.list.bottom + ui_scaled(6, s, 2);
    const int bh = ui_scaled(28, s, 18);
    const int bw = (b.right - b.left - 4 * gap) / 5;
    g.enter = { float(b.left), float(by), float(bw), float(bh) };
    g.reset = { float(b.left + bw + gap), float(by), float(bw), float(bh) };
    g.dock_kepler = {
        float(b.left + 2 * (bw + gap)), float(by), float(bw), float(bh)
    };
    g.dock_cygnus = {
        float(b.left + 3 * (bw + gap)), float(by), float(bw), float(bh)
    };
    g.save = {
        float(b.left + 4 * (bw + gap)), float(by), float(bw), float(bh)
    };
    const int ty = by + bh + gap;
    const int tw = (b.right - b.left - 5 * gap) / 6;
    for (int i = 0; i < 4; i++) {
        g.econ[i] = {
            float(b.left + i * (tw + gap)), float(ty), float(tw),
            float(bh)
        };
    }
    g.sim[0] = {
        float(b.left + 4 * (tw + gap)), float(ty), float(tw), float(bh)
    };
    g.sim[1] = {
        float(b.left + 5 * (tw + gap)), float(ty), float(tw), float(bh)
    };
    const int sy = ty + bh + gap;
    const int sw = (b.right - b.left - gap) / 2;
    g.spawn_friendly = {
        float(b.left), float(sy), float(sw), float(bh)
    };
    g.spawn_hostile = {
        float(b.left + sw + gap), float(sy), float(sw), float(bh)
    };
    return g;
}

rep_geom rep_geometry(const content_box& b) {
    const float s = b.s;
    rep_geom g;
    g.row_top = b.top + ui_scaled(22, s);
    g.row_height = ui_scaled(78, s, 58);
    const int gap = ui_scaled(4, s, 2);
    const int bh = ui_scaled(26, s, 18);
    const int bw = ui_scaled(64, s, 40);
    for (int i = 0; i < 3; i++) {
        const int y = g.row_top + i * g.row_height + ui_scaled(40, s, 28);
        for (int j = 0; j < 4; j++) {
            g.presets[i][j] = {
                float(b.left + ui_scaled(8, s) + j * (bw + gap)),
                float(y), float(bw), float(bh)
            };
        }
    }
    return g;
}

resources_geom resources_geometry(const content_box& b) {
    const float s = b.s;
    resources_geom g;
    const int gap = ui_scaled(4, s, 2);
    const int bh = ui_scaled(26, s, 18);
    g.aurels_y = b.top;
    const int aw = ui_scaled(62, s, 42);
    for (int i = 0; i < 4; i++) {
        g.aurels_buttons[i] = {
            float(b.right - 4 * aw - 3 * gap + i * (aw + gap)),
            float(b.top), float(aw), float(ui_scaled(24, s, 16))
        };
    }
    g.station_y = b.top + ui_scaled(30, s);
    const int sw = ui_scaled(140, s, 86);
    g.station_buttons[0] = {
        float(b.left), float(g.station_y), float(sw), float(bh)
    };
    g.station_buttons[1] = {
        float(b.left + sw + gap), float(g.station_y), float(sw), float(bh)
    };
    const int list_top = g.station_y + ui_scaled(32, s);
    g.list = make_list(list_top, list_top + ui_scaled(176, s), s);
    const int iy = g.list.bottom + ui_scaled(6, s, 2);
    const int iw = (b.right - b.left - 5 * gap) / 6;
    for (int i = 0; i < 6; i++) {
        g.item_buttons[i] = {
            float(b.left + i * (iw + gap)), float(iy), float(iw), float(bh)
        };
    }
    g.drone_y = iy + bh + ui_scaled(8, s, 3);
    const int dw = ui_scaled(112, s, 70);
    g.drone_buttons[0] = {
        float(b.right - 2 * dw - gap), float(g.drone_y), float(dw),
        float(bh)
    };
    g.drone_buttons[1] = {
        float(b.right - dw), float(g.drone_y), float(dw), float(bh)
    };
    g.skill_y = g.drone_y + bh + ui_scaled(8, s, 3);
    const int nw = ui_scaled(28, s, 20);
    g.skill_next = {
        float(b.right - nw), float(g.skill_y), float(nw), float(bh)
    };
    g.skill_prev = {
        float(b.right - 2 * nw - gap), float(g.skill_y), float(nw),
        float(bh)
    };
    const int ky = g.skill_y + ui_scaled(28, s, 20);
    const int kw = (b.right - b.left - 4 * gap) / 5;
    for (int i = 0; i < 5; i++) {
        g.skill_buttons[i] = {
            float(b.left + i * (kw + gap)), float(ky), float(kw), float(bh)
        };
    }
    return g;
}

clone_geom clone_geometry(const content_box& b) {
    const float s = b.s;
    clone_geom g;
    g.info_y = b.top;
    const int list_top = b.top + ui_scaled(46, s);
    g.list = make_list(list_top, list_top + ui_scaled(210, s), s);
    const int gap = ui_scaled(4, s, 2);
    const int bh = ui_scaled(28, s, 18);
    const int by = g.list.bottom + ui_scaled(6, s, 2);
    const int bw = (b.right - b.left - 3 * gap) / 4;
    g.give = { float(b.left), float(by), float(bw), float(bh) };
    g.install = {
        float(b.left + bw + gap), float(by), float(bw), float(bh)
    };
    g.remove = {
        float(b.left + 2 * (bw + gap)), float(by), float(bw), float(bh)
    };
    g.update_home = {
        float(b.left + 3 * (bw + gap)), float(by), float(bw), float(bh)
    };
    g.ship_y = by + bh + ui_scaled(8, s, 3);
    const int sy = g.ship_y + ui_scaled(24, s, 16);
    g.damage = { float(b.left), float(sy), float(bw), float(bh) };
    g.kill = {
        float(b.left + bw + gap), float(sy), float(bw), float(bh)
    };
    g.repair = {
        float(b.left + 2 * (bw + gap)), float(sy), float(bw), float(bh)
    };
    g.respawn = {
        float(b.left + 3 * (bw + gap)), float(sy), float(bw), float(bh)
    };
    return g;
}

target_geom target_geometry(const content_box& b) {
    const float s = b.s;
    target_geom g;
    g.info_y = b.top;
    const int list_top = b.top + ui_scaled(108, s);
    g.list = make_list(list_top, list_top + ui_scaled(210, s), s);
    const int gap = ui_scaled(4, s, 2);
    const int bh = ui_scaled(28, s, 18);
    const int by = g.list.bottom + ui_scaled(6, s, 2);
    const int bw = ui_scaled(180, s, 110);
    g.clear = { float(b.left), float(by), float(bw), float(bh) };
    g.kill = {
        float(b.left + bw + gap), float(by), float(bw), float(bh)
    };
    return g;
}

scene_id chosen_station(int choice) {
    return choice == 1 ? scene_id::cygnus_relay : scene_id::station;
}

bool dockable_station(scene_id station) {
    return clone_station_valid(station);
}

}

void dev_panel::open() {
    visible_ = true;
    dragging_ = false;
    rect_ = default_rect();
    tab_ = tab::world;
    scene_selected_initialized_ = false;
    if (item_catalog_size() > 0) {
        item_selected_ = 0;
    }
    implant_selected_ = 0;
    skill_selected_ = 0;
    target_selected_ = 0;
}

void dev_panel::close() {
    visible_ = false;
    dragging_ = false;
}

bool dev_panel::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return dragging_
        || CheckCollisionPointRec(GetMousePosition(), rect_);
}

bool dev_panel::on_escape() {
    if (!visible_) {
        return false;
    }
    close();
    return true;
}

Rectangle dev_panel::default_rect() const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float screen_w = float(GetScreenWidth());
    const float screen_h = float(GetScreenHeight());
    const float width = std::max(
        std::min(float(ui_scaled(int(kPanelWidth), s)), screen_w - 2 * margin),
        320.0f);
    const float height = std::max(
        std::min(float(ui_scaled(int(kPanelHeight), s)), screen_h - 2 * margin),
        260.0f);
    return {
        (screen_w - width) * 0.5f,
        (screen_h - height) * 0.5f,
        width,
        height
    };
}

dev_panel::layout dev_panel::layout_for(const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.scale = s;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);
    l.tabs_top = int(panel.y) + l.header_height;
    l.tabs_height = ui_scaled(int(kTabHeight), s);
    l.content_top = l.tabs_top + l.tabs_height + l.padding;
    l.content_bottom = int(panel.y + panel.height) - l.padding;
    l.content_left = int(panel.x) + l.padding;
    l.content_right = int(panel.x + panel.width) - l.padding;
    const int gap = ui_scaled(4, s, 2);
    const float tab_w =
        (panel.width - 2.0f * float(l.padding) - float(gap) * 4.0f) / 5.0f;
    for (int i = 0; i < 5; i++) {
        l.tabs[i] = {
            panel.x + float(l.padding) + i * (tab_w + float(gap)),
            float(l.tabs_top + ui_scaled(2, s, 1)),
            tab_w,
            float(l.tabs_height - ui_scaled(4, s, 2))
        };
    }
    return l;
}

int dev_panel::tab_at(const layout& l, Vector2 mouse) const {
    for (int i = 0; i < 5; i++) {
        if (CheckCollisionPointRec(mouse, l.tabs[i])) {
            return i;
        }
    }
    return -1;
}

dev_panel_result dev_panel::update(const dev_panel_context& ctx) {
    dev_panel_result result;
    if (!visible_) {
        return result;
    }
    const Rectangle desired = default_rect();
    if (int(rect_.width) != int(desired.width)
        || int(rect_.height) != int(desired.height)) {
        rect_.width = desired.width;
        rect_.height = desired.height;
        dragging_ = false;
    }
    const float min_x = float(ui_window_left_limit());
    const float max_x = std::max(
        float(GetScreenWidth() - int(rect_.width)), min_x);
    rect_.x = std::clamp(rect_.x, min_x, max_x);
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(GetScreenHeight() - int(rect_.height), 0)));

    const layout l = layout_for(rect_);
    const content_box b = content_box_for(rect_);
    const Vector2 mouse = GetMousePosition();

    if (!scene_selected_initialized_) {
        if (ctx.scene) {
            for (int i = 0; i < kSceneCount; i++) {
                if (kSceneList[i] == ctx.scene->id()) {
                    scene_selected_ = i;
                    break;
                }
            }
        }
        scene_selected_initialized_ = true;
    }
    if (item_catalog_size() > 0) {
        item_selected_ = std::clamp(item_selected_, 0,
                                    item_catalog_size() - 1);
    }
    if (implant_definition_count() > 0) {
        implant_selected_ = std::clamp(implant_selected_, 0,
                                       implant_definition_count() - 1);
    }
    if (skill_definition_count() > 0) {
        skill_selected_ = std::clamp(skill_selected_, 0,
                                     skill_definition_count() - 1);
    }
    const int hostile_count =
        ctx.scene ? int(ctx.scene->hostiles().size()) : 0;
    if (hostile_count > 0) {
        target_selected_ = std::clamp(target_selected_, 0, hostile_count - 1);
    } else {
        target_selected_ = 0;
    }
    scene_selected_ = std::clamp(scene_selected_, 0, kSceneCount - 1);

    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f && CheckCollisionPointRec(mouse, rect_)) {
        switch (tab_) {
        case tab::world: {
            const world_geom g = world_geometry(b);
            scroll_by_wheel(scene_scroll_, kSceneCount, g.list.rows_visible);
            break;
        }
        case tab::resources: {
            const resources_geom g = resources_geometry(b);
            scroll_by_wheel(item_scroll_, item_catalog_size(),
                            g.list.rows_visible);
            break;
        }
        case tab::clone: {
            const clone_geom g = clone_geometry(b);
            scroll_by_wheel(implant_scroll_, implant_definition_count(),
                            g.list.rows_visible);
            break;
        }
        case tab::target: {
            const target_geom g = target_geometry(b);
            scroll_by_wheel(target_scroll_, hostile_count,
                            g.list.rows_visible);
            break;
        }
        case tab::reputation:
            break;
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, l.close)) {
            close();
            return result;
        }
        const int tab_index = tab_at(l, mouse);
        if (tab_index >= 0) {
            tab_ = static_cast<tab>(tab_index);
            return result;
        }
        if (mouse.y >= l.panel.y
            && mouse.y <= l.panel.y + float(l.header_height)) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
            return result;
        }
        if (CheckCollisionPointRec(mouse, rect_)) {
            switch (tab_) {
            case tab::world: return update_world(l, ctx);
            case tab::reputation: return update_reputation(l, ctx);
            case tab::resources: return update_resources(l, ctx);
            case tab::clone: return update_clone(l, ctx);
            case tab::target: return update_target(l, ctx);
            }
        }
    }

    if (dragging_) {
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            dragging_ = false;
        } else {
            rect_.x = mouse.x - drag_offset_.x;
            rect_.y = mouse.y - drag_offset_.y;
            rect_.x = std::clamp(rect_.x, min_x, max_x);
            rect_.y = std::clamp(
                rect_.y, 0.0f,
                float(std::max(GetScreenHeight() - int(rect_.height), 0)));
        }
    }
    return result;
}

dev_panel_result dev_panel::update_world(const layout&,
                                         const dev_panel_context& ctx) {
    dev_panel_result result;
    const content_box b = content_box_for(rect_);
    const world_geom g = world_geometry(b);
    const Vector2 mouse = GetMousePosition();
    const int row = list_row_at(g.list, b, mouse, scene_scroll_, kSceneCount);
    if (row >= 0) {
        scene_selected_ = row;
        return result;
    }
    const bool can_jump = !ctx.in_pod && !ctx.player_dead;
    if (can_jump && CheckCollisionPointRec(mouse, g.enter)) {
        result.action = dev_panel_action::goto_scene;
        result.scene = kSceneList[scene_selected_];
        return result;
    }
    if (can_jump && CheckCollisionPointRec(mouse, g.reset)) {
        result.action = dev_panel_action::reset_scene;
        return result;
    }
    if (can_jump && CheckCollisionPointRec(mouse, g.dock_kepler)) {
        result.action = dev_panel_action::dock_at;
        result.station = scene_id::station;
        return result;
    }
    if (can_jump && CheckCollisionPointRec(mouse, g.dock_cygnus)) {
        result.action = dev_panel_action::dock_at;
        result.station = scene_id::cygnus_relay;
        return result;
    }
    if (CheckCollisionPointRec(mouse, g.save)) {
        result.action = dev_panel_action::manual_save;
        return result;
    }
    const double econ_seconds[4] = {
        60.0, 3600.0, 86400.0, 7.0 * 86400.0 + 3600.0
    };
    for (int i = 0; i < 4; i++) {
        if (CheckCollisionPointRec(mouse, g.econ[i])) {
            result.action = dev_panel_action::skip_economy;
            result.seconds = econ_seconds[i];
            return result;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (CheckCollisionPointRec(mouse, g.sim[i])) {
            result.action = dev_panel_action::step_simulation;
            result.seconds = i == 0 ? 1.0 : 5.0;
            return result;
        }
    }
    const bool can_spawn = can_jump && !ctx.docked && ctx.scene;
    if (can_spawn && CheckCollisionPointRec(mouse, g.spawn_friendly)) {
        result.action = dev_panel_action::spawn_friendly_ship;
        return result;
    }
    if (can_spawn && CheckCollisionPointRec(mouse, g.spawn_hostile)) {
        result.action = dev_panel_action::spawn_hostile_ship;
        return result;
    }
    return result;
}

dev_panel_result dev_panel::update_reputation(
    const layout&, const dev_panel_context& ctx) {
    dev_panel_result result;
    if (!ctx.reputation) {
        return result;
    }
    const content_box b = content_box_for(rect_);
    const rep_geom g = rep_geometry(b);
    const Vector2 mouse = GetMousePosition();
    const faction_def* defs = faction_definitions();
    for (int i = 0; i < faction_count(); i++) {
        for (int j = 0; j < 4; j++) {
            if (CheckCollisionPointRec(mouse, g.presets[i][j])) {
                result.action = dev_panel_action::set_standing;
                result.faction = defs[i].id;
                result.amount = kStandingPresets[j];
                return result;
            }
        }
    }
    return result;
}

dev_panel_result dev_panel::update_resources(
    const layout&, const dev_panel_context& ctx) {
    dev_panel_result result;
    const content_box b = content_box_for(rect_);
    const resources_geom g = resources_geometry(b);
    const Vector2 mouse = GetMousePosition();
    const int item_count = item_catalog_size();
    const int row = list_row_at(g.list, b, mouse, item_scroll_, item_count);
    if (row >= 0) {
        item_selected_ = row;
        return result;
    }
    for (int i = 0; i < 4; i++) {
        if (CheckCollisionPointRec(mouse, g.aurels_buttons[i])) {
            const int deltas[4] = { 500, 1000, 10000, 0 };
            result.action = dev_panel_action::set_aurels;
            result.amount = i == 3 ? 0 : ctx.aurels + deltas[i];
            return result;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (CheckCollisionPointRec(mouse, g.station_buttons[i])) {
            station_choice_ = i;
            return result;
        }
    }
    if (item_count > 0) {
        const item_def& item = item_catalog()[item_selected_];
        const scene_id station = chosen_station(station_choice_);
        const int counts[3] = { 1, 10, 100 };
        const int station_actions[3] = {
            0, 1, 2
        };
        for (int i = 0; i < 3; i++) {
            if (CheckCollisionPointRec(mouse, g.item_buttons[station_actions[i]])) {
                result.action = dev_panel_action::add_station_item;
                result.station = station;
                result.item_id = item.id;
                result.amount = counts[i];
                return result;
            }
        }
        if (CheckCollisionPointRec(mouse, g.item_buttons[3])) {
            result.action = dev_panel_action::remove_station_item;
            result.station = station;
            result.item_id = item.id;
            result.amount = 1;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.item_buttons[4])) {
            result.action = dev_panel_action::add_ship_item;
            result.item_id = item.id;
            result.amount = 1;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.item_buttons[5])) {
            result.action = dev_panel_action::add_ship_item;
            result.item_id = item.id;
            result.amount = 10;
            return result;
        }
    }
    if (ctx.fleet && ctx.fleet->has_active()) {
        if (CheckCollisionPointRec(mouse, g.drone_buttons[0])) {
            result.action = dev_panel_action::add_drone;
            result.item_id = "light_drone";
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.drone_buttons[1])) {
            result.action = dev_panel_action::add_drone;
            result.item_id = "mining_drone";
            return result;
        }
    }
    if (skill_definition_count() > 0) {
        if (CheckCollisionPointRec(mouse, g.skill_prev)) {
            skill_selected_ =
                (skill_selected_ + skill_definition_count() - 1)
                % skill_definition_count();
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_next)) {
            skill_selected_ =
                (skill_selected_ + 1) % skill_definition_count();
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_buttons[0])) {
            result.action = dev_panel_action::set_skill_level;
            result.index = skill_selected_;
            result.level = 0;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_buttons[1])) {
            result.action = dev_panel_action::set_skill_level;
            result.index = skill_selected_;
            result.level = 1;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_buttons[2])) {
            result.action = dev_panel_action::set_skill_level;
            result.index = skill_selected_;
            result.level = kSkillMaxLevel;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_buttons[3])) {
            const int idx = skill_index_for_id("drones");
            if (idx >= 0) {
                result.action = dev_panel_action::set_skill_level;
                result.index = idx;
                result.level = 1;
            }
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.skill_buttons[4])) {
            const int idx = skill_index_for_id("mining_drone_operation");
            if (idx >= 0) {
                result.action = dev_panel_action::set_skill_level;
                result.index = idx;
                result.level = 1;
            }
            return result;
        }
    }
    return result;
}

dev_panel_result dev_panel::update_clone(const layout&,
                                         const dev_panel_context& ctx) {
    dev_panel_result result;
    const content_box b = content_box_for(rect_);
    const clone_geom g = clone_geometry(b);
    const Vector2 mouse = GetMousePosition();
    const int implant_count = implant_definition_count();
    const int row =
        list_row_at(g.list, b, mouse, implant_scroll_, implant_count);
    if (row >= 0) {
        implant_selected_ = row;
        return result;
    }
    const implant_def* selected = implant_count > 0
        ? &implant_definitions()[implant_selected_]
        : nullptr;
    const bool clone_ready = ctx.clone && ctx.storage && ctx.docked
        && dockable_station(ctx.dock_origin);
    if (selected && clone_ready
        && CheckCollisionPointRec(mouse, g.give)) {
        result.action = dev_panel_action::add_station_item;
        result.station = ctx.dock_origin;
        result.item_id = selected->id;
        result.amount = 1;
        return result;
    }
    if (selected && clone_ready
        && CheckCollisionPointRec(mouse, g.install)
        && clone_can_install(*ctx.clone, *ctx.storage, ctx.dock_origin,
                             selected->id)) {
        result.action = dev_panel_action::clone_install;
        result.implant_id = selected->id;
        return result;
    }
    if (selected && clone_ready
        && CheckCollisionPointRec(mouse, g.remove)
        && clone_can_remove(*ctx.clone, selected->slot)) {
        result.action = dev_panel_action::clone_remove;
        result.slot = selected->slot;
        return result;
    }
    if (clone_ready && CheckCollisionPointRec(mouse, g.update_home)
        && clone_can_update_home(*ctx.clone, ctx.aurels, ctx.dock_origin)) {
        result.action = dev_panel_action::clone_update_home;
        return result;
    }
    if (ctx.player_ship && !ctx.player_ship->destroyed()) {
        if (CheckCollisionPointRec(mouse, g.damage)) {
            result.action = dev_panel_action::damage_player_ship;
            result.amount = 50;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.kill)) {
            result.action = dev_panel_action::kill_player_ship;
            return result;
        }
        if (CheckCollisionPointRec(mouse, g.repair)) {
            result.action = dev_panel_action::repair_player_ship;
            return result;
        }
    }
    if ((ctx.in_pod || ctx.player_dead)
        && CheckCollisionPointRec(mouse, g.respawn)) {
        result.action = dev_panel_action::respawn_at_clone_station;
        return result;
    }
    return result;
}

dev_panel_result dev_panel::update_target(const layout&,
                                          const dev_panel_context& ctx) {
    dev_panel_result result;
    const content_box b = content_box_for(rect_);
    const target_geom g = target_geometry(b);
    const Vector2 mouse = GetMousePosition();
    const int hostile_count =
        ctx.scene ? int(ctx.scene->hostiles().size()) : 0;
    const int row =
        list_row_at(g.list, b, mouse, target_scroll_, hostile_count);
    if (row >= 0) {
        target_selected_ = row;
        result.action = dev_panel_action::select_target;
        result.index = row;
        return result;
    }
    if (ctx.scene && CheckCollisionPointRec(mouse, g.clear)) {
        result.action = dev_panel_action::clear_target;
        return result;
    }
    if (hostile_count > 0 && CheckCollisionPointRec(mouse, g.kill)) {
        result.action = dev_panel_action::kill_target;
        result.index = target_selected_;
        return result;
    }
    return result;
}

void dev_panel::draw(const dev_panel_context& ctx) const {
    if (!visible_) {
        return;
    }
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const float s = l.scale;
    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int tab_font = ui_scaled(11, s, 8);
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(11, s, 8);
    const int button_font = ui_scaled(11, s, 8);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    DrawText("DEV PANEL", x + l.padding, y + ui_scaled(6, s),
             title_font, kTextBright);
    char subtitle[192];
    const std::string site =
        ctx.scene ? scene_label(ctx.scene->id()) : std::string("-");
    snprintf(subtitle, sizeof(subtitle),
             "F3 CLOSE   AURELS %d   SITE %s", ctx.aurels, site.c_str());
    DrawText(subtitle, x + l.padding, y + ui_scaled(32, s),
             subtitle_font, kAccentMuted);
    {
        const int right_x = x + width - l.padding - ui_scaled(30, s);
        char clock[96];
        if (ctx.market) {
            const long long refresh =
                (long long)std::llround(
                    ctx.market->npc_refresh_at - ctx.market->clock);
            snprintf(clock, sizeof(clock), "MKT %llds  NPC %+llds",
                     (long long)ctx.market->clock, refresh);
        } else {
            snprintf(clock, sizeof(clock), "MKT --");
        }
        draw_right(clock, right_x, y + ui_scaled(32, s), subtitle_font,
                   kMuted);
    }
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const char* tab_labels[5] = {
        "WORLD", "REP", "RESOURCES", "CLONE", "TARGET"
    };
    for (int i = 0; i < 5; i++) {
        const bool active = int(tab_) == i;
        const bool hovered = CheckCollisionPointRec(mouse, l.tabs[i]);
        draw_button(l.tabs[i], tab_labels[i], true, hovered, tab_font,
                    active);
        if (active) {
            DrawRectangle(int(l.tabs[i].x),
                          int(l.tabs[i].y + l.tabs[i].height) - 2,
                          int(l.tabs[i].width), 2, kAccent);
        }
    }

    switch (tab_) {
    case tab::world: draw_world(l, ctx); break;
    case tab::reputation: draw_reputation(l, ctx); break;
    case tab::resources: draw_resources(l, ctx); break;
    case tab::clone: draw_clone(l, ctx); break;
    case tab::target: draw_target(l, ctx); break;
    }
}

void dev_panel::draw_world(const layout&, const dev_panel_context& ctx) const {
    const content_box b = content_box_for(rect_);
    const world_geom g = world_geometry(b);
    const float s = b.s;
    const Vector2 mouse = GetMousePosition();
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(11, s, 8);
    const int button_font = ui_scaled(11, s, 8);

    char line[192];
    snprintf(line, sizeof(line), "CURRENT: %s",
             ctx.scene ? scene_label(ctx.scene->id()).c_str() : "-");
    DrawText(line, b.left, g.info_y, row_font, kTextBright);
    snprintf(line, sizeof(line), "STATE: %s%s%s   DOCK: %s",
             ctx.docked ? "DOCKED " : "IN SPACE ",
             ctx.in_pod ? "POD " : "",
             ctx.player_dead ? "DEAD" : "",
             station_label(ctx.dock_origin).c_str());
    DrawText(line, b.left, g.info_y + ui_scaled(18, s, 12), small_font,
             kAccentMuted);

    for (int i = 0; i < g.list.rows_visible; i++) {
        const int index = scene_scroll_ + i;
        if (index >= kSceneCount) {
            break;
        }
        const int row_y = g.list.top + i * g.list.row_height;
        const bool selected = index == scene_selected_;
        const bool hovered =
            list_row_at(g.list, b, mouse, scene_scroll_, kSceneCount) == index;
        if (selected) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowActive);
            DrawRectangle(b.left, row_y, 2, g.list.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowHover);
        } else if ((index % 2) == 1) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowStripe);
        }
        const std::string label = scene_label(kSceneList[index]);
        DrawText(label.c_str(), b.left + ui_scaled(6, s), row_y + 3,
                 row_font, selected ? WHITE : kText);
        if (ctx.scene && ctx.scene->id() == kSceneList[index]) {
            draw_right("CURRENT", b.right - 6, row_y + 3, small_font,
                       kAccent);
        }
    }
    draw_scrollbar(b, g.list, kSceneCount, scene_scroll_);

    const bool can_jump = !ctx.in_pod && !ctx.player_dead;
    draw_button(g.enter, "ENTER SITE", can_jump,
                CheckCollisionPointRec(mouse, g.enter), button_font);
    draw_button(g.reset, "RESET CURRENT", can_jump,
                CheckCollisionPointRec(mouse, g.reset), button_font);
    draw_button(g.dock_kepler, "DOCK KEPLER", can_jump,
                CheckCollisionPointRec(mouse, g.dock_kepler), button_font);
    draw_button(g.dock_cygnus, "DOCK CYGNUS", can_jump,
                CheckCollisionPointRec(mouse, g.dock_cygnus), button_font);
    draw_button(g.save, "SAVE", true,
                CheckCollisionPointRec(mouse, g.save), button_font);

    const char* econ_labels[4] = {
        "ECON +60s", "ECON +1h", "ECON +1d", "ECON +7d1h"
    };
    for (int i = 0; i < 4; i++) {
        draw_button(g.econ[i], econ_labels[i], true,
                    CheckCollisionPointRec(mouse, g.econ[i]), button_font);
    }
    draw_button(g.sim[0], "SIM +1s", true,
                CheckCollisionPointRec(mouse, g.sim[0]), button_font);
    draw_button(g.sim[1], "SIM +5s", true,
                CheckCollisionPointRec(mouse, g.sim[1]), button_font);
    const bool can_spawn = can_jump && !ctx.docked && ctx.scene;
    draw_button(g.spawn_friendly, "SPAWN FRIENDLY", can_spawn,
                CheckCollisionPointRec(mouse, g.spawn_friendly), button_font);
    draw_button(g.spawn_hostile, "SPAWN HOSTILE", can_spawn,
                CheckCollisionPointRec(mouse, g.spawn_hostile), button_font);
}

void dev_panel::draw_reputation(const layout&,
                                const dev_panel_context& ctx) const {
    const content_box b = content_box_for(rect_);
    const rep_geom g = rep_geometry(b);
    const float s = b.s;
    const Vector2 mouse = GetMousePosition();
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int button_font = ui_scaled(10, s, 8);

    DrawText("RAW STANDING: HOSTILE <= -50   REFUSES SERVICE <= -50   FRIENDLY >= 50",
             b.left, b.top, small_font, kAccentMuted);
    if (!ctx.reputation) {
        return;
    }
    const faction_def* defs = faction_definitions();
    const char* preset_labels[4] = { "-50", "0", "10", "50" };
    for (int i = 0; i < faction_count(); i++) {
        const faction_id id = defs[i].id;
        const int y = g.row_top + i * g.row_height;
        const int standing = reputation_standing(*ctx.reputation, id);
        const int broker = reputation_broker_fee_permille_for(
            *ctx.reputation, id);
        const int tax = reputation_sales_tax_permille_for(*ctx.reputation, id);
        char line[192];
        snprintf(line, sizeof(line), "%s   STANDING %d (%.1f)   %s",
                 defs[i].name, standing, standing / 10.0,
                 faction_state_text(*ctx.reputation, id));
        DrawText(line, b.left, y, row_font, kTextBright);
        snprintf(line, sizeof(line), "MARKET BROKER %.1f%%   SALES TAX %.1f%%",
                 broker / 10.0, tax / 10.0);
        DrawText(line, b.left, y + ui_scaled(18, s, 12), small_font, kMuted);
        for (int j = 0; j < 4; j++) {
            draw_button(g.presets[i][j], preset_labels[j], true,
                        CheckCollisionPointRec(mouse, g.presets[i][j]),
                        button_font, standing == kStandingPresets[j]);
        }
        if (i + 1 < faction_count()) {
            DrawRectangle(b.left, y + g.row_height - ui_scaled(10, s, 6),
                          b.right - b.left, 1, kDivider);
        }
    }
}

void dev_panel::draw_resources(const layout&,
                               const dev_panel_context& ctx) const {
    const content_box b = content_box_for(rect_);
    const resources_geom g = resources_geometry(b);
    const float s = b.s;
    const Vector2 mouse = GetMousePosition();
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(11, s, 8);
    const int button_font = ui_scaled(10, s, 8);
    const int item_count = item_catalog_size();
    const scene_id station = chosen_station(station_choice_);

    char line[192];
    snprintf(line, sizeof(line), "AURELS %d", ctx.aurels);
    DrawText(line, b.left, g.aurels_y + ui_scaled(4, s), row_font, kTextBright);
    const char* aurels_labels[4] = { "+500", "+1K", "+10K", "SET 0" };
    for (int i = 0; i < 4; i++) {
        draw_button(g.aurels_buttons[i], aurels_labels[i], true,
                    CheckCollisionPointRec(mouse, g.aurels_buttons[i]),
                    button_font);
    }

    draw_button(g.station_buttons[0], "STATION KEPLER", true,
                CheckCollisionPointRec(mouse, g.station_buttons[0]),
                button_font, station_choice_ == 0);
    draw_button(g.station_buttons[1], "STATION CYGNUS", true,
                CheckCollisionPointRec(mouse, g.station_buttons[1]),
                button_font, station_choice_ == 1);
    const item_def* selected_item = item_count > 0
        ? &item_catalog()[item_selected_]
        : nullptr;
    if (selected_item && ctx.storage) {
        snprintf(line, sizeof(line), "SELECTED: %s  ST x%d", selected_item->name,
                 ctx.storage->cargo_count(station, selected_item->id));
        draw_right(line, b.right, g.station_y + ui_scaled(4, s), small_font,
                   kAccentMuted);
    }

    if (item_count > 0) {
        const int ship_index = ctx.fleet && ctx.fleet->has_active()
            ? ctx.fleet->active_index()
            : -1;
        const player_ship_state* ship_state = nullptr;
        if (ship_index >= 0 && ctx.fleet) {
            ship_state = &ctx.fleet->at(ship_index);
        }
        for (int i = 0; i < g.list.rows_visible; i++) {
            const int index = item_scroll_ + i;
            if (index >= item_count) {
                break;
            }
            const int row_y = g.list.top + i * g.list.row_height;
            const bool selected = index == item_selected_;
            const bool hovered =
                list_row_at(g.list, b, mouse, item_scroll_, item_count) == index;
            if (selected) {
                DrawRectangle(b.left, row_y, b.right - b.left,
                              g.list.row_height, kRowActive);
                DrawRectangle(b.left, row_y, 2, g.list.row_height, kAccent);
            } else if (hovered) {
                DrawRectangle(b.left, row_y, b.right - b.left,
                              g.list.row_height, kRowHover);
            } else if ((index % 2) == 1) {
                DrawRectangle(b.left, row_y, b.right - b.left,
                              g.list.row_height, kRowStripe);
            }
            const item_def& item = item_catalog()[index];
            DrawText(item.name, b.left + ui_scaled(6, s), row_y + 3, row_font,
                     selected ? WHITE : kText);
            const int mid_x = b.left + (b.right - b.left) * 55 / 100;
            DrawText(item_kind_label(item.kind), mid_x, row_y + 3, small_font,
                     kMuted);
            char counts[64];
            const int st = ctx.storage
                ? ctx.storage->cargo_count(station, item.id)
                : 0;
            const int sh = ship_state
                ? player_fleet_cargo_count(*ship_state, item.id)
                : 0;
            snprintf(counts, sizeof(counts), "ST x%d  SHIP x%d", st, sh);
            draw_right(counts, b.right - 6, row_y + 3, small_font, kText);
        }
        draw_scrollbar(b, g.list, item_count, item_scroll_);
    } else {
        DrawText("ITEM CATALOG EMPTY", b.left, g.list.top, row_font, kMuted);
    }

    const char* item_labels[6] = {
        "ST +1", "ST +10", "ST +100", "RM 1", "SHIP +1", "SHIP +10"
    };
    for (int i = 0; i < 6; i++) {
        draw_button(g.item_buttons[i], item_labels[i], item_count > 0,
                    CheckCollisionPointRec(mouse, g.item_buttons[i]),
                    button_font);
    }

    int light_drones = 0;
    int mining_drones = 0;
    if (ctx.fleet && ctx.fleet->has_active()) {
        light_drones =
            player_fleet_drone_count(ctx.fleet->active(), "light_drone");
        mining_drones =
            player_fleet_drone_count(ctx.fleet->active(), "mining_drone");
    }
    snprintf(line, sizeof(line), "SHIP BAY: LIGHT DRONE x%d   MINING DRONE x%d",
             light_drones, mining_drones);
    DrawText(line, b.left, g.drone_y + ui_scaled(5, s), row_font, kText);
    draw_button(g.drone_buttons[0], "+ LIGHT",
                ctx.fleet && ctx.fleet->has_active(),
                CheckCollisionPointRec(mouse, g.drone_buttons[0]), button_font);
    draw_button(g.drone_buttons[1], "+ MINING",
                ctx.fleet && ctx.fleet->has_active(),
                CheckCollisionPointRec(mouse, g.drone_buttons[1]), button_font);

    if (skill_definition_count() > 0) {
        const skill_def& skill = skill_definitions()[skill_selected_];
        const int level = ctx.skills
            ? skill_level(*ctx.skills, skill_selected_)
            : 0;
        snprintf(line, sizeof(line), "SKILL: %s   LV %d", skill.name, level);
        DrawText(line, b.left, g.skill_y + ui_scaled(5, s), row_font,
                 kTextBright);
        draw_button(g.skill_prev, "<", true,
                    CheckCollisionPointRec(mouse, g.skill_prev), button_font);
        draw_button(g.skill_next, ">", true,
                    CheckCollisionPointRec(mouse, g.skill_next), button_font);
        const char* skill_labels[5] = {
            "LV 0", "LV 1", "LV 5", "DRONES 1", "MINING 1"
        };
        for (int i = 0; i < 5; i++) {
            draw_button(g.skill_buttons[i], skill_labels[i],
                        ctx.skills != nullptr,
                        CheckCollisionPointRec(mouse, g.skill_buttons[i]),
                        button_font);
        }
    }
}

void dev_panel::draw_clone(const layout&,
                           const dev_panel_context& ctx) const {
    const content_box b = content_box_for(rect_);
    const clone_geom g = clone_geometry(b);
    const float s = b.s;
    const Vector2 mouse = GetMousePosition();
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(11, s, 8);
    const int button_font = ui_scaled(10, s, 8);

    char line[192];
    if (ctx.clone) {
        snprintf(line, sizeof(line), "CLONE HOME: %s   DOCK: %s   AURELS %d",
                 station_label(ctx.clone->home_station).c_str(),
                 station_label(ctx.dock_origin).c_str(), ctx.aurels);
        DrawText(line, b.left, g.info_y, row_font, kTextBright);
        const implant_bonuses bonuses = implant_bonuses_for(*ctx.clone);
        snprintf(line, sizeof(line),
                 "BONUS: WPN x%.2f  MIN x%.2f  RPR x%.2f  CAP x%.2f  TRN x%.2f",
                 bonuses.weapon_damage_mult, bonuses.mining_yield_mult,
                 bonuses.repair_mult, bonuses.capacitor_capacity_mult,
                 bonuses.training_speed_mult);
        DrawText(line, b.left, g.info_y + ui_scaled(18, s, 12), small_font,
                 kAccentMuted);
    }

    const int implant_count = implant_definition_count();
    const bool clone_ready = ctx.clone && ctx.storage && ctx.docked
        && dockable_station(ctx.dock_origin);
    for (int i = 0; i < g.list.rows_visible; i++) {
        const int index = implant_scroll_ + i;
        if (index >= implant_count) {
            break;
        }
        const int row_y = g.list.top + i * g.list.row_height;
        const bool selected = index == implant_selected_;
        const bool hovered =
            list_row_at(g.list, b, mouse, implant_scroll_, implant_count) == index;
        if (selected) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowActive);
            DrawRectangle(b.left, row_y, 2, g.list.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowHover);
        } else if ((index % 2) == 1) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowStripe);
        }
        const implant_def& def = implant_definitions()[index];
        const int owned = ctx.storage && clone_ready
            ? ctx.storage->cargo_count(ctx.dock_origin, def.id)
            : 0;
        const char* installed = ctx.clone
            ? clone_implant_in_slot(*ctx.clone, def.slot)
            : nullptr;
        const bool is_installed =
            installed != nullptr && TextIsEqual(installed, def.id);
        const bool slot_busy = installed != nullptr && !is_installed;
        char name[96];
        snprintf(name, sizeof(name), "%s [%s] +%d%%",
                 def.name, implant_slot_name(def.slot),
                 int(def.bonus * 100.0f + 0.5f));
        DrawText(name, b.left + ui_scaled(6, s), row_y + 3, row_font,
                 selected ? WHITE : kText);
        char storage_text[48];
        snprintf(storage_text, sizeof(storage_text), "ST x%d", owned);
        draw_right(storage_text, b.right - ui_scaled(70, s), row_y + 3,
                   small_font, kText);
        if (is_installed) {
            draw_right("INSTALLED", b.right - 6, row_y + 3, small_font,
                       kReady);
        } else if (slot_busy) {
            draw_right("SLOT BUSY", b.right - 6, row_y + 3, small_font,
                       kLocked);
        } else if (owned > 0) {
            draw_right("READY", b.right - 6, row_y + 3, small_font, kAccent);
        } else {
            draw_right("-", b.right - 6, row_y + 3, small_font, kMuted);
        }
    }
    draw_scrollbar(b, g.list, implant_count, implant_scroll_);

    const implant_def* selected = implant_count > 0
        ? &implant_definitions()[implant_selected_]
        : nullptr;
    const bool can_give = selected && clone_ready;
    const bool can_install = selected && clone_ready
        && clone_can_install(*ctx.clone, *ctx.storage, ctx.dock_origin,
                             selected->id);
    const bool can_remove = selected && clone_ready && ctx.clone
        && clone_can_remove(*ctx.clone, selected->slot);
    const bool can_update = clone_ready
        && clone_can_update_home(*ctx.clone, ctx.aurels, ctx.dock_origin);
    draw_button(g.give, "GIVE +1", can_give,
                CheckCollisionPointRec(mouse, g.give), button_font);
    draw_button(g.install, "INSTALL", can_install,
                CheckCollisionPointRec(mouse, g.install), button_font);
    draw_button(g.remove, "REMOVE", can_remove,
                CheckCollisionPointRec(mouse, g.remove), button_font);
    draw_button(g.update_home, "UPDATE HOME", can_update,
                CheckCollisionPointRec(mouse, g.update_home), button_font);

    const bool has_ship = ctx.player_ship != nullptr;
    const bool ship_alive = has_ship && !ctx.player_ship->destroyed();
    if (has_ship) {
        if (ship_alive) {
            const ship_durability& h = ctx.player_ship->health();
            const ship_durability& m = ctx.player_ship->max_health();
            snprintf(line, sizeof(line),
                     "PLAYER SHIP: SHIELD %.0f/%.0f  ARMOR %.0f/%.0f  HULL %.0f/%.0f%s",
                     h.shield, m.shield, h.armor, m.armor,
                     h.structure, m.structure,
                     ctx.in_pod ? "  (POD)" : "");
        } else {
            snprintf(line, sizeof(line), "PLAYER SHIP: DESTROYED%s",
                     ctx.in_pod ? "  (POD)" : "");
        }
        DrawText(line, b.left, g.ship_y, row_font, kTextBright);
    } else {
        DrawText("PLAYER SHIP: NONE", b.left, g.ship_y, row_font, kMuted);
    }
    draw_button(g.damage, "DAMAGE 50%", ship_alive,
                CheckCollisionPointRec(mouse, g.damage), button_font);
    draw_button(g.kill, ctx.in_pod ? "KILL POD" : "KILL SHIP", ship_alive,
                CheckCollisionPointRec(mouse, g.kill), button_font);
    draw_button(g.repair, "REPAIR", ship_alive,
                CheckCollisionPointRec(mouse, g.repair), button_font);
    draw_button(g.respawn, "RESPAWN", ctx.in_pod || ctx.player_dead,
                CheckCollisionPointRec(mouse, g.respawn), button_font,
                ctx.player_dead);
}

void dev_panel::draw_target(const layout&,
                            const dev_panel_context& ctx) const {
    const content_box b = content_box_for(rect_);
    const target_geom g = target_geometry(b);
    const float s = b.s;
    const Vector2 mouse = GetMousePosition();
    const int small_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(11, s, 8);
    const int button_font = ui_scaled(10, s, 8);
    const int hostile_count =
        ctx.scene ? int(ctx.scene->hostiles().size()) : 0;
    const int line_step = ui_scaled(18, s, 12);

    char line[256];
    snprintf(line, sizeof(line), "ACTIVE SCENE: %s   HOSTILES %d",
             ctx.scene ? scene_label(ctx.scene->id()).c_str() : "-",
             hostile_count);
    DrawText(line, b.left, g.info_y, row_font, kTextBright);

    const ship* target_ship =
        ctx.target && ctx.target->kind() == target_kind::ship
        ? static_cast<const ship*>(ctx.target)
        : nullptr;
    int info_y = g.info_y + line_step;
    if (target_ship) {
        snprintf(line, sizeof(line), "TARGET: %s   FACTION %s   %s",
                 target_ship->target_name(),
                 faction_short_name(target_ship->faction()),
                 target_ship->target_type());
        DrawText(line, b.left, info_y, row_font, kAccent);
        info_y += line_step;
        const std::string ai_text = ctx.scene
            ? ctx.scene->ai_debug_text(target_ship)
            : std::string();
        DrawText(ai_text.empty() ? "AI: --" : ai_text.c_str(),
                 b.left, info_y, row_font, kReady);
        info_y += line_step;
        const nav_command& nav = target_ship->navigation();
        snprintf(line, sizeof(line), "NAV %s   RANGE %.1f   TARGET %s",
                 nav_mode_text(nav.mode), nav.range,
                 targetable_name(target_ship->current_target()));
        DrawText(line, b.left, info_y, small_font, kText);
        info_y += line_step;
        if (ctx.player_ship) {
            const float distance = Vector3Distance(
                ctx.player_ship->position(), target_ship->aim_point());
            const targetable* attacker = target_ship->recent_attacker();
            snprintf(line, sizeof(line),
                     "DIST %.1f   RECENT ATTACKER %s",
                     distance, attacker ? attacker->target_name() : "NONE");
            DrawText(line, b.left, info_y, small_font,
                     attacker ? kLocked : kMuted);
        }
    } else {
        DrawText("NO SHIP TARGET SELECTED", b.left, info_y, row_font, kMuted);
        info_y += line_step;
        DrawText("SELECT A HOSTILE FROM THE LIST OR CLICK A SHIP",
                 b.left, info_y, small_font, kMuted);
    }

    const std::vector<ship*>* hostiles =
        ctx.scene ? &ctx.scene->hostiles() : nullptr;
    for (int i = 0; i < g.list.rows_visible; i++) {
        const int index = target_scroll_ + i;
        if (!hostiles || index >= int(hostiles->size())) {
            break;
        }
        const int row_y = g.list.top + i * g.list.row_height;
        const ship* unit = (*hostiles)[index];
        if (!unit) {
            continue;
        }
        const bool selected = index == target_selected_;
        const bool is_target = ctx.target == unit;
        const bool hovered =
            list_row_at(g.list, b, mouse, target_scroll_, hostile_count)
            == index;
        if (selected) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowActive);
            DrawRectangle(b.left, row_y, 2, g.list.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowHover);
        } else if ((index % 2) == 1) {
            DrawRectangle(b.left, row_y, b.right - b.left,
                          g.list.row_height, kRowStripe);
        }
        char label[160];
        snprintf(label, sizeof(label), "%d  %s  [%s]",
                 index, unit->target_name(),
                 faction_short_name(unit->faction()));
        DrawText(label, b.left + ui_scaled(6, s), row_y + 3, row_font,
                 selected || is_target ? WHITE : kText);
        if (ctx.player_ship) {
            char dist[32];
            snprintf(dist, sizeof(dist), "%.0f",
                     Vector3Distance(ctx.player_ship->position(),
                                     unit->aim_point()));
            draw_right(dist, b.right - 6, row_y + 3, small_font, kMuted);
        }
        if (is_target) {
            draw_right("TARGET", b.right - ui_scaled(52, s), row_y + 3,
                       small_font, kAccent);
        }
    }
    draw_scrollbar(b, g.list, hostile_count, target_scroll_);

    draw_button(g.clear, "CLEAR TARGET", ctx.scene != nullptr,
                CheckCollisionPointRec(mouse, g.clear), button_font);
    draw_button(g.kill, "KILL TARGET", hostile_count > 0,
                CheckCollisionPointRec(mouse, g.kill), button_font);
    DrawText("KILL TARGET USES take_damage (NO ATTACK RECORD FOR AI AGGRO)",
             b.left, g.kill.y + g.kill.height + ui_scaled(6, s, 3),
             small_font, kMuted);
}
