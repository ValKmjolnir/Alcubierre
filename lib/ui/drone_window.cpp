#include "ui/drone_window.hpp"

#include <algorithm>
#include <cstdio>

#include "drone/drone.hpp"
#include "object/drone.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "ui/close_button.hpp"
#include "ui/side_bar.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 440.0f;
constexpr float kPanelHeight = 440.0f;
constexpr float kMargin = 24.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 54.0f;
constexpr float kRowHeight = 50.0f;
constexpr float kActionHeight = 34.0f;
constexpr float kButtonGap = 8.0f;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kShadow { 0, 0, 0, 110 };
const Color kShield { 70, 160, 255, 255 };
const Color kArmor { 255, 190, 95, 255 };
const Color kHull { 255, 106, 90, 255 };
const Color kTrack { 26, 32, 42, 230 };
const Color kNotice { 255, 190, 95, 255 };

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

const char* task_label(drone_task task) {
    switch (task) {
    case drone_task::escort: return "ESCORT";
    case drone_task::engage: return "ENGAGING";
    case drone_task::returning: return "RETURNING";
    case drone_task::mining: return "MINING";
    case drone_task::hauling: return "HAULING";
    }
    return "";
}

struct drone_window_info {
    const ship_class_def* ship_class = nullptr;
    int active_count = 0;
    float used_bandwidth = 0.0f;
    float bay_used = 0.0f;
    bool has_stowed = false;
    bool has_stowed_combat = false;
    bool has_stowed_mining = false;
    bool has_launched_mining = false;
    bool can_launch = false;
    bool can_recall = false;
    bool can_mine = false;
    bool can_engage = false;
    const char* launch_hint = nullptr;
    const char* mine_hint = nullptr;
};

drone_window_info build_info(const drone_window_context& context) {
    drone_window_info info;
    if (!context.ship_state) {
        return info;
    }
    info.ship_class =
        find_ship_class(context.ship_state->class_id.c_str());
    info.bay_used = player_fleet_drone_bay_used(*context.ship_state);
    for (const player_drone_state& entry : context.ship_state->drones) {
        const drone_def* def = find_drone(entry.drone_id.c_str());
        if (!def) {
            continue;
        }
        info.has_stowed = true;
        if (def->role == drone_role::mining) {
            info.has_stowed_mining = true;
        } else {
            info.has_stowed_combat = true;
        }
    }
    if (context.deployed) {
        for (const drone* candidate : *context.deployed) {
            if (!candidate || !candidate->active_combatant()) {
                continue;
            }
            info.active_count++;
            info.used_bandwidth += candidate->def().bandwidth;
            if (candidate->def().role == drone_role::mining) {
                info.has_launched_mining = true;
            }
        }
    }
    const float bandwidth_cap =
        info.ship_class ? info.ship_class->drone_bandwidth : 0.0f;
    if (info.ship_class != nullptr && context.max_active > 0
        && info.active_count < context.max_active) {
        for (const player_drone_state& entry : context.ship_state->drones) {
            const drone_def* def = find_drone(entry.drone_id.c_str());
            if (!def) {
                continue;
            }
            if (def->role == drone_role::mining && !context.mining_skill) {
                continue;
            }
            if (info.used_bandwidth + def->bandwidth
                <= bandwidth_cap + 1e-4f) {
                info.can_launch = true;
                break;
            }
        }
    }
    if (!info.can_launch) {
        if (!info.ship_class || info.ship_class->drone_bay <= 0.0f
            || info.ship_class->drone_bandwidth <= 0.0f) {
            info.launch_hint = "NO DRONE BAY";
        } else if (context.max_active <= 0) {
            info.launch_hint = "TRAIN DRONES SKILL";
        } else if (info.active_count >= context.max_active) {
            info.launch_hint = "ACTIVE CAP REACHED";
        } else if (!info.has_stowed) {
            info.launch_hint = nullptr;
        } else if (!context.mining_skill && info.has_stowed_mining
                   && !info.has_stowed_combat) {
            info.launch_hint = "TRAIN MINING DRONE OPERATION";
        } else {
            info.launch_hint = "NOT ENOUGH BANDWIDTH";
        }
    }
    info.can_recall = info.active_count > 0;
    info.can_mine = info.has_launched_mining && context.mining_skill
        && context.mine_target_valid;
    if (info.can_mine
        && context.mine_target_distance > context.control_range + 1e-4f) {
        info.mine_hint = "OUT OF RANGE - MINE WILL APPROACH";
    } else if (!info.can_mine
               && (context.mine_target_valid || info.has_launched_mining)) {
        if (!context.mining_skill) {
            info.mine_hint = "TRAIN MINING DRONE OPERATION";
        } else if (!info.has_launched_mining) {
            info.mine_hint = "LAUNCH A MINING DRONE";
        } else if (!context.mine_target_valid) {
            info.mine_hint = "SELECT AN ASTEROID TARGET";
        }
    }
    info.can_engage = info.active_count > 0
        && context.target_valid
        && context.target_distance <= context.control_range + 1e-4f;
    return info;
}

}

void drone_window::open() {
    visible_ = true;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    rect_ = initial_layout().panel;
}

void drone_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    rect_ = {};
}

bool drone_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

drone_window::layout drone_window::initial_layout() const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());
    const float left = float(side_bar::width()) + margin;
    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float width = std::max(std::min(
        desired_width, screen_width - left - margin), 160.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)),
        screen_height - 2.0f * margin),
        float(ui_scaled(180, s)));
    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
    });
}

drone_window::layout drone_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);
    l.content_top = int(panel.y) + l.header_height + l.padding;
    l.row_height = ui_scaled(int(kRowHeight), s, 34);
    const int gap = ui_scaled(int(kButtonGap), s, 4);
    const int action_height = ui_scaled(int(kActionHeight), s, 22);
    const int action_top = int(panel.y + panel.height) - l.padding
        - action_height;
    const float width =
        (panel.width - 2.0f * l.padding - 3.0f * gap) / 4.0f;
    l.launch = { panel.x + l.padding, float(action_top), width,
                 float(action_height) };
    l.recall = { panel.x + l.padding + width + gap, float(action_top),
                 width, float(action_height) };
    l.mine = { panel.x + l.padding + 2.0f * (width + gap),
               float(action_top), width, float(action_height) };
    l.engage = { panel.x + l.padding + 3.0f * (width + gap),
                 float(action_top), width, float(action_height) };
    return l;
}

drone_window_result drone_window::update(
    const drone_window_context& context) {
    drone_window_result result;
    if (!visible_) {
        return result;
    }
    const layout initial = initial_layout();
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
    const drone_window_info info = build_info(context);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
        } else if (CheckCollisionPointRec(mouse, l.launch)) {
            pressed_kind_ = press_kind::launch;
        } else if (CheckCollisionPointRec(mouse, l.recall)) {
            pressed_kind_ = press_kind::recall;
        } else if (CheckCollisionPointRec(mouse, l.mine)) {
            pressed_kind_ = press_kind::mine;
        } else if (CheckCollisionPointRec(mouse, l.engage)) {
            pressed_kind_ = press_kind::engage;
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
        return result;
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind kind = pressed_kind_;
    pressed_kind_ = press_kind::none;
    if (kind == press_kind::close) {
        if (CheckCollisionPointRec(mouse, l.close)) {
            close();
        }
        return result;
    }
    if (kind == press_kind::launch && info.can_launch
        && CheckCollisionPointRec(mouse, l.launch)) {
        result.action = drone_window_action::launch;
    } else if (kind == press_kind::recall && info.can_recall
               && CheckCollisionPointRec(mouse, l.recall)) {
        result.action = drone_window_action::recall_all;
    } else if (kind == press_kind::mine && info.can_mine
               && CheckCollisionPointRec(mouse, l.mine)) {
        result.action = drone_window_action::mine;
    } else if (kind == press_kind::engage && info.can_engage
               && CheckCollisionPointRec(mouse, l.engage)) {
        result.action = drone_window_action::engage;
    }
    return result;
}

void drone_window::draw(const drone_window_context& context) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int row_title_font = ui_scaled(14, s, 10);
    const int small_font = ui_scaled(11, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);
    const drone_window_info info = build_info(context);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);
    DrawText("DRONES", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);

    const float bay_cap = info.ship_class ? info.ship_class->drone_bay : 0.0f;
    const float bw_cap =
        info.ship_class ? info.ship_class->drone_bandwidth : 0.0f;
    char header[96];
    snprintf(header, sizeof(header), "BAY %.0f/%.0f m3  BW %.0f/%.0f",
             info.bay_used, bay_cap, info.used_bandwidth, bw_cap);
    draw_right(header, int(l.close.x) - ui_scaled(10, s),
               y + (l.header_height - small_font) / 2, small_font, kMuted);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    int row_y = l.content_top;
    const int right_x = int(l.panel.x + l.panel.width) - l.padding - 2;
    const int text_x = x + l.padding + 2;
    int live_index = 0;
    if (context.deployed) {
        for (const drone* candidate : *context.deployed) {
            if (!candidate || !candidate->active_combatant()) {
                continue;
            }
            if (row_y + l.row_height > int(l.launch.y) - 60) {
                break;
            }
            if ((live_index % 2) == 1) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height,
                              kRowStripe);
            }
            DrawText(candidate->def().name, text_x, row_y + 5,
                     row_title_font, kTextBright);
            const drone_task task = candidate->task();
            if (task == drone_task::mining && candidate->mining_drone()) {
                char mine_text[32];
                snprintf(mine_text, sizeof(mine_text), "MINING %d%%",
                         int(candidate->mine_progress_fraction() * 100.0f));
                draw_right(mine_text, right_x, row_y + 6, small_font, kReady);
            } else {
                draw_right(task_label(task), right_x, row_y + 6, small_font,
                           task == drone_task::engage
                               || task == drone_task::hauling
                               ? kReady
                               : task == drone_task::returning ? kMuted : kText);
            }
            const ship_durability health = candidate->health();
            const ship_durability maximum = candidate->max_health();
            const float fractions[3] = {
                maximum.shield > 0.0f ? health.shield / maximum.shield : 0.0f,
                maximum.armor > 0.0f ? health.armor / maximum.armor : 0.0f,
                maximum.structure > 0.0f
                    ? health.structure / maximum.structure : 0.0f,
            };
            const Color colors[3] = { kShield, kArmor, kHull };
            const int bar_x = text_x;
            const int bar_width = width - l.padding * 2 - 4;
            const int bar_height = ui_scaled(3, s, 2);
            for (int b = 0; b < 3; b++) {
                const int bar_y = row_y + 24 + b * (bar_height + 2);
                DrawRectangle(bar_x, bar_y, bar_width, bar_height, kTrack);
                const float fraction = std::clamp(fractions[b], 0.0f, 1.0f);
                const int fill = int(bar_width * fraction);
                if (fill > 0) {
                    DrawRectangle(bar_x, bar_y, fill, bar_height, colors[b]);
                }
            }
            row_y += l.row_height;
            live_index++;
        }
    }

    if (live_index == 0) {
        DrawText("NO DRONES LAUNCHED", text_x, row_y + 6, small_font, kMuted);
        row_y += l.row_height;
    }

    const int summary_y = int(l.launch.y) - ui_scaled(52, s, 32);
    char active_text[64];
    snprintf(active_text, sizeof(active_text), "ACTIVE %d / %d",
             info.active_count, context.max_active);
    DrawText(active_text, text_x, summary_y, small_font,
             info.active_count >= context.max_active
                 && context.max_active > 0 ? kReady : kText);
    char bay_text[160];
    int written = 0;
    const drone_def* defs = drone_definitions();
    const int def_count = drone_definition_count();
    for (int i = 0; i < def_count && context.ship_state; i++) {
        const int count = player_fleet_drone_count(
            *context.ship_state, defs[i].id);
        if (count <= 0) {
            continue;
        }
        const int added = snprintf(
            bay_text + written,
            sizeof(bay_text) - static_cast<size_t>(written),
            "%s%s x%d", written > 0 ? "   " : "", defs[i].name, count);
        if (added > 0) {
            written += added;
        }
        if (written >= int(sizeof(bay_text))) {
            written = int(sizeof(bay_text)) - 1;
            break;
        }
    }
    if (written == 0) {
        snprintf(bay_text, sizeof(bay_text), "BAY EMPTY");
    }
    DrawText(bay_text, text_x,
             summary_y + ui_scaled(16, s, 12), small_font, kText);
    if (info.launch_hint) {
        DrawText(info.launch_hint, text_x,
                 summary_y + ui_scaled(31, s, 23), small_font, kNotice);
    } else if (info.mine_hint) {
        DrawText(info.mine_hint, text_x,
                 summary_y + ui_scaled(31, s, 23), small_font, kNotice);
    }

    const int button_font = ui_scaled(14, s, 10);
    draw_button(l.launch, "LAUNCH", info.can_launch,
                CheckCollisionPointRec(mouse, l.launch), button_font);
    draw_button(l.recall, "RECALL ALL", info.can_recall,
                CheckCollisionPointRec(mouse, l.recall), button_font);
    draw_button(l.mine, "MINE", info.can_mine,
                CheckCollisionPointRec(mouse, l.mine), button_font);
    draw_button(l.engage, "ENGAGE", info.can_engage,
                CheckCollisionPointRec(mouse, l.engage), button_font);
}
