#include "ui/scanner_window.hpp"

#include <algorithm>
#include <cstdio>

#include "exploration/anomaly.hpp"
#include "exploration/probe.hpp"
#include "exploration/scan.hpp"
#include "ui/close_button.hpp"
#include "ui/side_bar.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 520.0f;
constexpr float kPanelHeight = 480.0f;
constexpr float kMargin = 24.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 54.0f;
constexpr float kTabHeight = 26.0f;
constexpr float kRowHeight = 64.0f;
constexpr float kActionHeight = 36.0f;
constexpr float kProbeRowHeight = 24.0f;
constexpr int kMaxSignals = 16;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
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

int collect_visible(const scan_state& scan, const char* system,
                    bool include_completed, int* out) {
    if (!system || !out) {
        return 0;
    }
    const signal_def* defs = signal_definitions();
    const int def_count = signal_definition_count();
    int count = 0;
    for (int i = 0; i < def_count && i < int(scan.signals.size()); i++) {
        if (!TextIsEqual(defs[i].system, system)) {
            continue;
        }
        if (!include_completed
            && scan_signal_state(scan, i) == signal_state::completed) {
            continue;
        }
        if (count < kMaxSignals) {
            out[count++] = i;
        }
    }
    return count;
}

int collect_anomalies(const anomaly_state& anomalies, const char* system,
                      int* out) {
    if (!system || !out) {
        return 0;
    }
    int indices[kMaxSignals];
    const int listed =
        anomaly_indices_in_system(system, indices, kMaxSignals);
    int count = 0;
    for (int i = 0; i < listed; i++) {
        if (anomaly_is_completed(anomalies, indices[i])) {
            continue;
        }
        out[count++] = indices[i];
    }
    return count;
}

int find_index(const int* indices, int count, int signal) {
    for (int i = 0; i < count; i++) {
        if (indices[i] == signal) {
            return i;
        }
    }
    return -1;
}

float visual_progress(const scan_state& scan, int index) {
    float progress = scan_signal_progress(scan, index);
    if (scan_active_signal(scan) == index) {
        const signal_def& def = signal_definitions()[index];
        if (def.cycles_required > 0) {
            progress += scan_cycle_progress(scan) /
                static_cast<float>(def.cycles_required);
        }
    }
    if (progress > 1.0f) {
        progress = 1.0f;
    }
    return progress;
}

}

void scanner_window::open() {
    visible_ = true;
    tab_ = tab::signals;
    selected_ = -1;
    scroll_ = 0;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_tab_ = tab::signals;
    pressed_index_ = -1;
    rect_ = initial_layout().panel;
}

void scanner_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool scanner_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

scanner_window::layout scanner_window::initial_layout() const {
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

scanner_window::layout scanner_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);
    l.tab_height = ui_scaled(int(kTabHeight), s, 18);
    const int tabs_y = int(panel.y) + l.header_height;
    const float tab_width = (panel.width - 2.0f * l.padding) * 0.5f;
    l.tab_signals = {
        panel.x + l.padding, float(tabs_y), tab_width, float(l.tab_height)
    };
    l.tab_anomalies = {
        l.tab_signals.x + tab_width, float(tabs_y), tab_width,
        float(l.tab_height)
    };
    l.rows_top = tabs_y + l.tab_height + l.padding;
    const int action_top = int(panel.y + panel.height) - l.padding
        - ui_scaled(int(kActionHeight), s, 22);
    l.action = {
        panel.x + l.padding,
        float(action_top),
        panel.width - 2.0f * l.padding,
        float(ui_scaled(int(kActionHeight), s, 22))
    };
    l.row_height = ui_scaled(int(kRowHeight), s, 40);
    l.probe_row_height = ui_scaled(int(kProbeRowHeight), s, 18);
    l.probe_row_top = action_top - ui_scaled(8, s) - l.probe_row_height;
    const float button_width = float(ui_scaled(84, s, 56));
    l.recall = {
        panel.x + panel.width - l.padding - button_width,
        float(l.probe_row_top),
        button_width,
        float(l.probe_row_height)
    };
    l.launch = {
        l.recall.x - ui_scaled(6, s) - button_width,
        float(l.probe_row_top),
        button_width,
        float(l.probe_row_height)
    };
    l.rows_bottom = l.probe_row_top - ui_scaled(8, s);
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 1);
    return l;
}

int scanner_window::row_at(const layout& l, Vector2 mouse,
                           int row_count) const {
    if (mouse.x < l.panel.x + 1.0f
        || mouse.x > l.panel.x + l.panel.width - 1.0f) {
        return -1;
    }
    if (mouse.y < float(l.rows_top) || mouse.y >= float(l.rows_bottom)) {
        return -1;
    }
    const int visible = int(mouse.y - float(l.rows_top)) / l.row_height;
    if (visible < 0 || visible >= l.rows_visible) {
        return -1;
    }
    const int index = scroll_ + visible;
    return index < row_count ? index : -1;
}

scanner_window_result scanner_window::update(
    const scan_state& scan, const anomaly_state& anomalies,
    const scanner_probe_info& probes, const char* current_system) {
    scanner_window_result result;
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

    int indices[kMaxSignals];
    const int row_count = tab_ == tab::signals
        ? collect_visible(scan, current_system, false, indices)
        : collect_anomalies(anomalies, current_system, indices);
    if (find_index(indices, row_count, selected_) < 0) {
        selected_ = row_count > 0 ? indices[0] : -1;
    }
    const int max_scroll = std::max(row_count - l.rows_visible, 0);
    scroll_ = std::clamp(scroll_, 0, max_scroll);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, l.tab_signals)) {
            pressed_kind_ = press_kind::tab;
            pressed_tab_ = tab::signals;
        } else if (CheckCollisionPointRec(mouse, l.tab_anomalies)) {
            pressed_kind_ = press_kind::tab;
            pressed_tab_ = tab::anomalies;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
        } else if (tab_ == tab::signals
                   && CheckCollisionPointRec(mouse, l.launch)) {
            pressed_kind_ = press_kind::launch;
        } else if (tab_ == tab::signals
                   && CheckCollisionPointRec(mouse, l.recall)) {
            pressed_kind_ = press_kind::recall;
        } else if (CheckCollisionPointRec(mouse, l.action)) {
            pressed_kind_ = press_kind::action;
        } else {
            const int row = row_at(l, mouse, row_count);
            if (row >= 0) {
                pressed_kind_ = press_kind::row;
                pressed_index_ = indices[row];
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
        return result;
    }

    if (CheckCollisionPointRec(mouse, l.panel)) {
        const float wheel = GetMouseWheelMove();
        if (wheel > 0.0f) {
            scroll_--;
        } else if (wheel < 0.0f) {
            scroll_++;
        }
        scroll_ = std::clamp(scroll_, 0, max_scroll);
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind kind = pressed_kind_;
    const int pressed_signal = pressed_index_;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;

    if (kind == press_kind::close && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }
    if (kind == press_kind::tab) {
        const Rectangle target = pressed_tab_ == tab::signals
            ? l.tab_signals
            : l.tab_anomalies;
        if (CheckCollisionPointRec(mouse, target) && tab_ != pressed_tab_) {
            tab_ = pressed_tab_;
            selected_ = -1;
            scroll_ = 0;
        }
        return result;
    }
    if (kind == press_kind::launch) {
        if (tab_ == tab::signals
            && CheckCollisionPointRec(mouse, l.launch)
            && probe_can_launch(probe_state { probes.in_space },
                                probes.in_cargo)) {
            result.action = scanner_action::launch_probe;
        }
        return result;
    }
    if (kind == press_kind::recall) {
        if (tab_ == tab::signals
            && CheckCollisionPointRec(mouse, l.recall)
            && probes.in_space > 0) {
            result.action = scanner_action::recall_probes;
        }
        return result;
    }
    if (kind == press_kind::row) {
        const int row = row_at(l, mouse, row_count);
        if (row >= 0 && indices[row] == pressed_signal) {
            selected_ = pressed_signal;
        }
        return result;
    }
    if (kind != press_kind::action
        || !CheckCollisionPointRec(mouse, l.action)) {
        return result;
    }
    if (selected_ < 0 || find_index(indices, row_count, selected_) < 0) {
        return result;
    }

    if (tab_ == tab::signals) {
        const signal_state state = scan_signal_state(scan, selected_);
        if (state == signal_state::resolved && scan_can_warp(scan, selected_)) {
            result.action = scanner_action::warp;
            result.index = selected_;
        } else if (state == signal_state::unknown
                   && scan_active_signal(scan) < 0
                   && probes.in_space > 0
                   && scan_can_start_cycle(scan, selected_, current_system)) {
            result.action = scanner_action::scan;
            result.index = selected_;
        }
    } else if (anomaly_can_warp(anomalies, selected_)) {
        result.action = scanner_action::warp_anomaly;
        result.index = selected_;
    }
    return result;
}

void scanner_window::draw(const scan_state& scan,
                          const anomaly_state& anomalies,
                          const scanner_probe_info& probes,
                          const char* current_system) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int row_title_font = ui_scaled(14, s, 10);
    const int small_font = ui_scaled(11, s, 9);
    const int tab_font = ui_scaled(12, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);
    DrawText("PROBE SCANNER", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);
    const int system_x = int(l.close.x) - ui_scaled(10, s);
    draw_right(current_system ? current_system : "NO SYSTEM",
               system_x, y + (l.header_height - small_font) / 2,
               small_font, kMuted);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    auto draw_tab = [&](const Rectangle& rect, const char* label, bool active) {
        DrawRectangleRec(rect, active ? kRowActive : kBackground);
        DrawRectangleLinesEx(rect, 1.0f, active ? kAccent : kBorder);
        if (active) {
            DrawRectangle(int(rect.x), int(rect.y + rect.height) - 2,
                          int(rect.width), 2, kAccent);
        }
        const int tw = MeasureText(label, tab_font);
        DrawText(label,
                 int(rect.x + (rect.width - tw) * 0.5f),
                 int(rect.y + (rect.height - tab_font) * 0.5f),
                 tab_font, active ? WHITE : kMuted);
    };
    draw_tab(l.tab_signals, "SIGNALS", tab_ == tab::signals);
    draw_tab(l.tab_anomalies, "ANOMALIES", tab_ == tab::anomalies);

    int indices[kMaxSignals];
    const int row_count = tab_ == tab::signals
        ? collect_visible(scan, current_system, false, indices)
        : collect_anomalies(anomalies, current_system, indices);
    const int right_x = int(l.panel.x + l.panel.width) - l.padding - 2;

    if (row_count == 0) {
        DrawText(tab_ == tab::signals
                     ? "NO SIGNALS IN SYSTEM"
                     : "NO ANOMALIES IN SYSTEM",
                 x + l.padding, l.rows_top + 8, small_font, kMuted);
    }

    for (int visible = 0; visible < l.rows_visible; visible++) {
        const int row = scroll_ + visible;
        if (row >= row_count) {
            break;
        }
        const int index = indices[row];
        const int row_y = l.rows_top + visible * l.row_height;
        const bool selected = index == selected_;
        const bool hovered = row_at(l, mouse, row_count) == row;
        if (selected) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowActive);
            DrawRectangle(x + 1, row_y, 2, l.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowHover);
        } else if ((row % 2) == 1) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowStripe);
        }

        const int text_x = int(l.panel.x) + l.padding + 2;
        if (tab_ == tab::signals) {
            const signal_def& def = signal_definitions()[index];
            const signal_state state = scan_signal_state(scan, index);
            const float progress = visual_progress(scan, index);
            const bool resolved = state == signal_state::resolved;

            DrawText(resolved ? def.name : "UNKNOWN SIGNAL", text_x,
                     row_y + 6, row_title_font,
                     selected ? WHITE : kTextBright);
            draw_right(resolved ? signal_kind_label(def.kind) : "SIGNAL",
                       right_x, row_y + 7, small_font,
                       resolved ? kReady : kMuted);

            char detail[96];
            if (resolved) {
                snprintf(detail, sizeof(detail), "RESOLVED - WARP AVAILABLE");
            } else if (scan_active_signal(scan) == index) {
                snprintf(detail, sizeof(detail), "SCANNING %d%% - STRENGTH %d%%",
                         int(scan_cycle_progress(scan) * 100.0f),
                         int(progress * 100.0f));
            } else {
                snprintf(detail, sizeof(detail), "SCAN STRENGTH %d%%",
                         int(progress * 100.0f));
            }
            DrawText(detail, text_x, row_y + 24, small_font,
                     resolved ? kReady : kText);

            const int bar_x = text_x;
            const int bar_y = row_y + l.row_height - ui_scaled(12, s, 8);
            const int bar_width = width - l.padding * 2 - 4;
            const int bar_height = ui_scaled(4, s, 2);
            DrawRectangle(bar_x, bar_y, bar_width, bar_height,
                          Color { 26, 32, 42, 230 });
            const int fill = int(bar_width * progress);
            if (fill > 0) {
                DrawRectangle(bar_x, bar_y, fill, bar_height,
                              resolved ? kReady : kAccent);
            }
        } else {
            const anomaly_def& def = anomaly_definitions()[index];
            DrawText(def.name, text_x, row_y + 6, row_title_font,
                     selected ? WHITE : kTextBright);
            draw_right(signal_kind_label(def.kind), right_x, row_y + 7,
                       small_font, kReady);
            DrawText("ANOMALY - WARP AVAILABLE", text_x, row_y + 24,
                     small_font, kReady);
        }
    }

    if (tab_ == tab::signals) {
        char probe_text[64];
        snprintf(probe_text, sizeof(probe_text), "PROBES  SPACE %d / CARGO %d",
                 probes.in_space, probes.in_cargo);
        DrawText(probe_text, int(l.panel.x) + l.padding,
                 l.probe_row_top + (l.probe_row_height - small_font) / 2,
                 small_font, kText);
        const bool can_launch = probe_can_launch(
            probe_state { probes.in_space }, probes.in_cargo);
        const bool can_recall = probes.in_space > 0;
        draw_button(l.launch, "LAUNCH", can_launch,
                    CheckCollisionPointRec(mouse, l.launch),
                    ui_scaled(12, s, 9));
        draw_button(l.recall, "RECALL", can_recall,
                    CheckCollisionPointRec(mouse, l.recall),
                    ui_scaled(12, s, 9));
    }

    bool can_act = false;
    const char* label = "START SCAN";
    if (selected_ < 0 || find_index(indices, row_count, selected_) < 0) {
        label = tab_ == tab::signals ? "SELECT SIGNAL" : "SELECT ANOMALY";
    } else if (tab_ == tab::signals) {
        const int active = scan_active_signal(scan);
        if (scan_signal_state(scan, selected_) == signal_state::resolved) {
            label = "WARP TO";
            can_act = scan_can_warp(scan, selected_);
        } else if (active == selected_) {
            label = "SCANNING";
        } else if (active >= 0) {
            label = "SCANNER BUSY";
        } else if (scan_can_start_cycle(scan, selected_, current_system)) {
            if (probes.in_space > 0) {
                can_act = true;
            } else {
                label = "NO PROBES IN SPACE";
            }
        }
    } else if (anomaly_can_warp(anomalies, selected_)) {
        label = "WARP TO";
        can_act = true;
    } else {
        label = "COMPLETED";
    }
    draw_button(l.action, label, can_act,
                CheckCollisionPointRec(mouse, l.action),
                ui_scaled(15, s, 11));
}
