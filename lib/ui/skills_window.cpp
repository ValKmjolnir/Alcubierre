#include "ui/skills_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "skills/skill.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelMinWidth = 420.0f;
constexpr float kNodeWidth = 176.0f;
constexpr float kNodeHeight = 48.0f;
constexpr float kNodeGapX = 32.0f;
constexpr float kNodeGapY = 10.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 12.0f;
constexpr float kHeaderHeight = 48.0f;
constexpr float kDetailHeight = 22.0f;
constexpr float kActionHeight = 34.0f;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kReadyDim { 90, 205, 150, 255 };
const Color kNode { 14, 20, 30, 255 };
const Color kNodeHover { 22, 33, 46, 255 };
const Color kNodeSelected { 0, 221, 255, 42 };
const Color kNodeLocked { 9, 13, 19, 255 };
const Color kNodeLockedBorder { 62, 74, 88, 200 };
const Color kLineMet { 0, 221, 255, 150 };
const Color kLineLocked { 70, 82, 96, 190 };
const Color kNodeBar { 26, 32, 42, 230 };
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

void draw_fit_text(const char* text, int x, int y, int max_width,
                   int font_size, int min_font, Color color) {
    int font = font_size;
    while (font > min_font && MeasureText(text, font) > max_width) {
        font--;
    }
    DrawText(text, x, y, font, color);
}

void draw_tree_edge(const Rectangle& from, const Rectangle& to, bool met) {
    const float x1 = from.x + from.width;
    const float y1 = from.y + from.height * 0.5f;
    const float x2 = to.x;
    const float y2 = to.y + to.height * 0.5f;
    const Color color = met ? kLineMet : kLineLocked;
    if (x2 <= x1 + 1.0f) {
        DrawLineEx({ x1, y1 }, { x2, y2 }, 1.5f, color);
        return;
    }
    const float mid = (x1 + x2) * 0.5f;
    DrawLineEx({ x1, y1 }, { mid, y1 }, 1.5f, color);
    DrawLineEx({ mid, y1 }, { mid, y2 }, 1.5f, color);
    DrawLineEx({ mid, y2 }, { x2, y2 }, 1.5f, color);
    DrawTriangle({ x2, y2 }, { x2 - 6.0f, y2 + 4.0f },
                 { x2 - 6.0f, y2 - 4.0f }, color);
}

}

void skills_window::open(const Rectangle& avoid) {
    visible_ = true;
    selected_ = 0;
    scroll_x_ = 0.0f;
    scroll_y_ = 0.0f;
    dragging_ = false;
    panning_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void skills_window::close() {
    visible_ = false;
    dragging_ = false;
    panning_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool skills_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

skills_window::layout skills_window::compute_layout(
    const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_height = float(GetScreenHeight());
    const layout metrics = layout_for({ 0.0f, 0.0f, 0.0f, 0.0f });
    const float small_gap = float(ui_scaled(6, s, 2));
    const float chrome_width = float(metrics.padding) * 2.0f;
    const float chrome_height = float(metrics.header_height)
        + float(metrics.padding) * 2.0f
        + float(metrics.detail_height)
        + float(metrics.action_height)
        + small_gap * 2.0f;
    const float desired_width = std::max(
        metrics.content_width + chrome_width,
        float(ui_scaled(int(kPanelMinWidth), s)));
    const float available = avoid.x - gap - margin;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float max_height = std::max(
        screen_height - 2.0f * margin, 1.0f);
    const float min_height = std::min(
        float(ui_scaled(200, s)), max_height);
    const float height = std::max(
        std::min(metrics.content_height + chrome_height, max_height),
        min_height);
    return layout_for({
        margin, (screen_height - height) * 0.5f, width, height
    });
}

skills_window::layout skills_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.detail_height = ui_scaled(int(kDetailHeight), s);
    l.action_height = ui_scaled(int(kActionHeight), s, 22);
    l.close = close_button_rect(panel);

    const int small_gap = ui_scaled(6, s, 2);
    const int action_top = int(panel.y + panel.height) - l.padding
        - l.action_height;
    const int detail_top = action_top - small_gap - l.detail_height;
    const int viewport_top = int(panel.y) + l.header_height + l.padding;
    const int viewport_bottom = detail_top - small_gap;
    l.viewport = {
        panel.x + float(l.padding),
        float(viewport_top),
        panel.width - 2.0f * float(l.padding),
        float(std::max(viewport_bottom - viewport_top, 1))
    };

    const int gap = ui_scaled(8, s, 4);
    const float content_width = panel.width - 2.0f * float(l.padding);
    float dequeue_width = std::max(
        float(ui_scaled(140, s, 76)), content_width * 0.26f);
    if (content_width - dequeue_width - float(gap) < 80.0f) {
        dequeue_width = std::max(
            content_width - float(gap) - 80.0f, 0.0f);
    }
    l.action = {
        panel.x + float(l.padding),
        float(action_top),
        content_width - dequeue_width - float(gap),
        float(l.action_height)
    };
    l.dequeue = {
        l.action.x + l.action.width + float(gap),
        float(action_top),
        dequeue_width,
        float(l.action_height)
    };

    const int count = skill_definition_count();
    const skill_def* defs = skill_definitions();
    const float node_w = float(ui_scaled(int(kNodeWidth), s, 110));
    const float node_h = float(ui_scaled(int(kNodeHeight), s, 36));
    const float gap_x = float(ui_scaled(int(kNodeGapX), s, 16));
    const float gap_y = float(ui_scaled(int(kNodeGapY), s, 6));
    l.node_width = node_w;
    l.node_height = node_h;
    l.content_width = 0.0f;
    l.content_height = 0.0f;
    l.nodes.reserve(static_cast<size_t>(std::max(count, 0)));
    if (count <= 0) {
        return l;
    }

    std::vector<int> depth(static_cast<size_t>(count), 0);
    for (int iter = 0; iter < count; iter++) {
        bool changed = false;
        for (int i = 0; i < count; i++) {
            const skill_def& def = defs[i];
            for (int p = 0; p < def.prereq_count; p++) {
                const int req = def.prereqs[p].skill;
                if (req < 0 || req >= count || req == i) {
                    continue;
                }
                const int candidate = std::min(depth[req] + 1, count - 1);
                if (candidate > depth[i]) {
                    depth[i] = candidate;
                    changed = true;
                }
            }
        }
        if (!changed) {
            break;
        }
    }

    int max_depth = 0;
    for (int i = 0; i < count; i++) {
        max_depth = std::max(max_depth, depth[i]);
    }
    std::vector<std::vector<int>> columns(
        static_cast<size_t>(max_depth + 1));
    for (int i = 0; i < count; i++) {
        columns[static_cast<size_t>(depth[i])].push_back(i);
    }

    std::vector<std::vector<int>> dependents(
        static_cast<size_t>(count));
    for (int i = 0; i < count; i++) {
        const skill_def& def = defs[i];
        for (int p = 0; p < def.prereq_count; p++) {
            const int req = def.prereqs[p].skill;
            if (req < 0 || req >= count || req == i
                || depth[req] >= depth[i]) {
                continue;
            }
            dependents[static_cast<size_t>(req)].push_back(i);
        }
    }
    std::vector<int> descendants(static_cast<size_t>(count), 0);
    for (int i = 0; i < count; i++) {
        std::vector<char> seen(static_cast<size_t>(count), 0);
        std::vector<int> stack { i };
        seen[static_cast<size_t>(i)] = 1;
        int total = 0;
        while (!stack.empty()) {
            const int current = stack.back();
            stack.pop_back();
            for (int child : dependents[static_cast<size_t>(current)]) {
                if (seen[static_cast<size_t>(child)]) {
                    continue;
                }
                seen[static_cast<size_t>(child)] = 1;
                total++;
                stack.push_back(child);
            }
        }
        descendants[static_cast<size_t>(i)] = total;
    }

    std::vector<float> y(static_cast<size_t>(count), 0.0f);
    std::vector<int>& roots = columns[0];
    std::sort(roots.begin(), roots.end(), [&](int a, int b) {
        if (descendants[static_cast<size_t>(a)]
            != descendants[static_cast<size_t>(b)]) {
            return descendants[static_cast<size_t>(a)]
                > descendants[static_cast<size_t>(b)];
        }
        return a < b;
    });
    for (size_t row = 0; row < roots.size(); row++) {
        y[static_cast<size_t>(roots[row])]
            = float(row) * (node_h + gap_y);
    }

    for (size_t c = 1; c < columns.size(); c++) {
        std::vector<int>& column = columns[c];
        std::vector<float> desired(static_cast<size_t>(count), 0.0f);
        for (int node : column) {
            const skill_def& def = defs[node];
            float sum = 0.0f;
            int parents = 0;
            for (int p = 0; p < def.prereq_count; p++) {
                const int req = def.prereqs[p].skill;
                if (req < 0 || req >= count || req == node
                    || depth[req] >= int(c)) {
                    continue;
                }
                sum += y[static_cast<size_t>(req)];
                parents++;
            }
            desired[static_cast<size_t>(node)]
                = parents > 0 ? sum / float(parents) : 0.0f;
            y[static_cast<size_t>(node)]
                = desired[static_cast<size_t>(node)];
        }
        std::sort(column.begin(), column.end(), [&](int a, int b) {
            if (desired[static_cast<size_t>(a)]
                != desired[static_cast<size_t>(b)]) {
                return desired[static_cast<size_t>(a)]
                    < desired[static_cast<size_t>(b)];
            }
            return a < b;
        });
        for (int iter = 0; iter < count * 3; iter++) {
            std::sort(column.begin(), column.end(), [&](int a, int b) {
                return y[static_cast<size_t>(a)]
                    < y[static_cast<size_t>(b)];
            });
            bool moved = false;
            for (size_t i = 0; i + 1 < column.size(); i++) {
                const int upper = column[i];
                const int lower = column[i + 1];
                const float overlap = (y[static_cast<size_t>(upper)]
                        + node_h + gap_y)
                    - y[static_cast<size_t>(lower)];
                if (overlap > 0.01f) {
                    const float delta = overlap * 0.5f;
                    y[static_cast<size_t>(upper)] -= delta;
                    y[static_cast<size_t>(lower)] += delta;
                    moved = true;
                }
            }
            if (!moved) {
                break;
            }
        }
        float min_y = 0.0f;
        for (int node : column) {
            min_y = std::min(min_y, y[static_cast<size_t>(node)]);
        }
        if (min_y < 0.0f) {
            for (int node : column) {
                y[static_cast<size_t>(node)] -= min_y;
            }
        }
    }

    float max_y = 0.0f;
    for (int i = 0; i < count; i++) {
        node_box box;
        box.skill = i;
        box.x = float(depth[i]) * (node_w + gap_x);
        box.y = y[static_cast<size_t>(i)];
        l.nodes.push_back(box);
        max_y = std::max(max_y, box.y + node_h);
    }
    l.content_width = float(max_depth) * (node_w + gap_x) + node_w;
    l.content_height = max_y;
    return l;
}

Rectangle skills_window::node_rect(const layout& l,
                                   const node_box& box) const {
    return {
        l.viewport.x + box.x - scroll_x_,
        l.viewport.y + box.y - scroll_y_,
        l.node_width,
        l.node_height
    };
}

int skills_window::node_at(const layout& l, Vector2 mouse) const {
    if (!CheckCollisionPointRec(mouse, l.viewport)) {
        return -1;
    }
    for (const node_box& box : l.nodes) {
        if (CheckCollisionPointRec(mouse, node_rect(l, box))) {
            return box.skill;
        }
    }
    return -1;
}

skills_window_result skills_window::update(const skill_state& skills,
                                           const Rectangle& avoid) {
    skills_window_result result;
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
    rect_.x = std::clamp(
        rect_.x, 0.0f,
        float(std::max(screen_width - int(rect_.width), 0)));
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(screen_height - int(rect_.height), 0)));
    layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int node_count = int(l.nodes.size());
    if (node_count > 0) {
        selected_ = std::clamp(selected_, 0, node_count - 1);
    }
    const float max_scroll_x = std::max(
        l.content_width - l.viewport.width, 0.0f);
    const float max_scroll_y = std::max(
        l.content_height - l.viewport.height, 0.0f);
    scroll_x_ = std::clamp(scroll_x_, 0.0f, max_scroll_x);
    scroll_y_ = std::clamp(scroll_y_, 0.0f, max_scroll_y);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        panning_ = false;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
        } else if (CheckCollisionPointRec(mouse, l.action)) {
            pressed_kind_ = press_kind::action;
        } else if (CheckCollisionPointRec(mouse, l.dequeue)) {
            pressed_kind_ = press_kind::dequeue;
        } else if (CheckCollisionPointRec(mouse, l.viewport)) {
            const int node = node_at(l, mouse);
            if (node >= 0) {
                pressed_kind_ = press_kind::node;
                pressed_index_ = node;
            } else {
                pressed_kind_ = press_kind::pan;
                panning_ = true;
                pan_origin_ = mouse;
                pan_scroll_x_ = scroll_x_;
                pan_scroll_y_ = scroll_y_;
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
            mouse.x - drag_offset_.x, 0.0f,
            float(std::max(screen_width - int(rect_.width), 0)));
        rect_.y = std::clamp(
            mouse.y - drag_offset_.y, 0.0f,
            float(std::max(screen_height - int(rect_.height), 0)));
        l = layout_for(rect_);
        return result;
    }

    if (panning_) {
        if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            scroll_x_ = std::clamp(
                pan_scroll_x_ - (mouse.x - pan_origin_.x),
                0.0f, max_scroll_x);
            scroll_y_ = std::clamp(
                pan_scroll_y_ - (mouse.y - pan_origin_.y),
                0.0f, max_scroll_y);
            return result;
        }
        panning_ = false;
    }

    if (CheckCollisionPointRec(mouse, l.panel)) {
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            const float step = float(ui_scaled(48,
                ui_metrics_current().hud_scale, 16));
            const bool horizontal = IsKeyDown(KEY_LEFT_SHIFT)
                || IsKeyDown(KEY_RIGHT_SHIFT);
            if (horizontal || max_scroll_y <= 0.0f) {
                scroll_x_ = std::clamp(
                    scroll_x_ - wheel * step, 0.0f, max_scroll_x);
            } else {
                scroll_y_ = std::clamp(
                    scroll_y_ - wheel * step, 0.0f, max_scroll_y);
            }
        }
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind kind = pressed_kind_;
    const int pressed_node = pressed_index_;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;

    if (kind == press_kind::close && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }
    if (kind == press_kind::node) {
        const int node = node_at(l, mouse);
        if (node >= 0 && node == pressed_node) {
            selected_ = node;
        }
        return result;
    }
    if (kind == press_kind::pan) {
        return result;
    }
    if (selected_ < 0 || selected_ >= node_count) {
        return result;
    }
    if (kind == press_kind::dequeue) {
        if (CheckCollisionPointRec(mouse, l.dequeue)
            && skill_queued_levels(skills, selected_) > 0) {
            result.action = skills_window_action::dequeue;
            result.index = selected_;
        }
        return result;
    }
    if (kind != press_kind::action
        || !CheckCollisionPointRec(mouse, l.action)) {
        return result;
    }
    const int active = skill_active(skills);
    if (skill_level(skills, selected_) >= kSkillMaxLevel
        || !skill_prerequisites_met(skills, selected_)) {
        return result;
    }
    if (active < 0) {
        if (skill_can_train(skills, selected_)) {
            result.action = skills_window_action::train;
            result.index = selected_;
        }
    } else if (skill_can_queue_more(skills, selected_)) {
        result.action = skills_window_action::queue;
        result.index = selected_;
    }
    return result;
}

void skills_window::draw(const skill_state& skills) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int node_name_font = ui_scaled(12, s, 9);
    const int node_small_font = ui_scaled(10, s, 8);
    const int detail_font = ui_scaled(11, s, 9);
    const int small_font = ui_scaled(11, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);
    DrawText("SKILL TREE", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);

    const skill_def* defs = skill_definitions();
    const int row_count = skill_definition_count();
    const int active = skill_active(skills);
    char header_status[96];
    Color status_color = kMuted;
    if (active >= 0 && active < row_count) {
        const int queued = skill_queue_size(skills);
        if (queued > 0) {
            snprintf(header_status, sizeof(header_status),
                     "TRAINING  %d%%  |  QUEUE %d",
                     int(skill_progress_fraction(skills, active) * 100.0f),
                     queued);
        } else {
            snprintf(header_status, sizeof(header_status),
                     "TRAINING  %d%%",
                     int(skill_progress_fraction(skills, active) * 100.0f));
        }
        status_color = kReady;
    } else {
        snprintf(header_status, sizeof(header_status), "NO SKILL TRAINING");
    }
    draw_right(header_status, int(l.close.x) - ui_scaled(10, s),
               y + (l.header_height - small_font) / 2, small_font,
               status_color);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const int hovered_node = node_at(l, mouse);
    const int inner_pad = ui_scaled(8, s, 4);
    const int bar_height = ui_scaled(3, s, 2);
    BeginScissorMode(int(l.viewport.x), int(l.viewport.y),
                     int(l.viewport.width), int(l.viewport.height));

    for (const node_box& box : l.nodes) {
        const skill_def& def = defs[box.skill];
        const Rectangle child = node_rect(l, box);
        for (int p = 0; p < def.prereq_count; p++) {
            const int req = def.prereqs[p].skill;
            if (req < 0 || req >= row_count || req == box.skill) {
                continue;
            }
            const node_box* parent = nullptr;
            for (const node_box& candidate : l.nodes) {
                if (candidate.skill == req) {
                    parent = &candidate;
                    break;
                }
            }
            if (!parent) {
                continue;
            }
            const bool met = skill_level(skills, req)
                >= def.prereqs[p].level;
            draw_tree_edge(node_rect(l, *parent), child, met);
        }
    }

    for (const node_box& box : l.nodes) {
        const int skill = box.skill;
        if (skill < 0 || skill >= row_count) {
            continue;
        }
        const Rectangle r = node_rect(l, box);
        if (r.x + r.width < l.viewport.x
            || r.x > l.viewport.x + l.viewport.width
            || r.y + r.height < l.viewport.y
            || r.y > l.viewport.y + l.viewport.height) {
            continue;
        }
        const skill_def& def = defs[skill];
        const int level = skill_level(skills, skill);
        const bool is_active = skill == active;
        const bool selected = skill == selected_;
        const bool maxed = level >= kSkillMaxLevel;
        const bool locked = !skill_prerequisites_met(skills, skill);
        const bool hovered = hovered_node == skill;
        const int queue_pos = skill_queue_position(skills, skill);
        const int queue_levels = skill_queued_levels(skills, skill);
        const float fraction = skill_progress_fraction(skills, skill);

        DrawRectangleRec(r, locked ? kNodeLocked
            : (hovered && !selected) ? kNodeHover : kNode);
        if (selected) {
            DrawRectangleRec(r, kNodeSelected);
        }
        Color border = kBorder;
        float thickness = 1.0f;
        if (locked) {
            border = kNodeLockedBorder;
        } else if (is_active) {
            border = kReady;
        } else if (maxed) {
            border = kReadyDim;
        } else if (queue_levels > 0) {
            border = kAccent;
        }
        if (selected) {
            border = kAccent;
            thickness = 2.0f;
        }
        DrawRectangleLinesEx(r, thickness, border);

        const int text_x = int(r.x) + inner_pad;
        const int text_right = int(r.x + r.width) - inner_pad;
        const int inner_width = text_right - text_x;
        const Color name_color = locked
            ? kMuted : (selected ? WHITE : kTextBright);
        draw_fit_text(def.name, text_x, int(r.y) + ui_scaled(5, s, 3),
                      inner_width, node_name_font, 8, name_color);

        char level_text[32];
        snprintf(level_text, sizeof(level_text), "LV %d/%d",
                 level, kSkillMaxLevel);
        const int level_width = MeasureText(level_text, node_small_font);
        const int line_y = int(r.y) + ui_scaled(21, s, 16);
        const Color level_color = locked ? kMuted
            : maxed ? kReady
            : is_active ? kReady
            : level > 0 ? kText : kMuted;
        draw_right(level_text, text_right, line_y, node_small_font,
                   level_color);

        char status[64];
        Color status_text_color = kMuted;
        if (locked) {
            snprintf(status, sizeof(status), "LOCKED");
        } else if (is_active) {
            if (queue_levels > 0) {
                snprintf(status, sizeof(status), "TRAIN %d%% Q%d",
                         int(fraction * 100.0f), queue_levels);
            } else {
                snprintf(status, sizeof(status), "TRAINING %d%%",
                         int(fraction * 100.0f));
            }
            status_text_color = kReady;
        } else if (maxed) {
            snprintf(status, sizeof(status), "MAX");
            status_text_color = kReady;
        } else if (queue_levels > 0) {
            if (queue_levels > 1) {
                snprintf(status, sizeof(status), "QUEUE #%d x%d",
                         queue_pos, queue_levels);
            } else {
                snprintf(status, sizeof(status), "QUEUE #%d", queue_pos);
            }
            status_text_color = kAccent;
        } else {
            snprintf(status, sizeof(status), "%d%%",
                     int(fraction * 100.0f));
            status_text_color = fraction > 0.0f ? kText : kMuted;
        }
        draw_fit_text(status, text_x, line_y,
                      std::max(inner_width - level_width
                          - ui_scaled(6, s, 3), 20),
                      node_small_font, 8, status_text_color);

        const int bar_y = int(r.y + r.height) - ui_scaled(9, s, 6);
        const int bar_width = inner_width;
        DrawRectangle(text_x, bar_y, bar_width, bar_height, kNodeBar);
        const int fill_width = int(float(bar_width) * fraction);
        if (fill_width > 0) {
            const Color bar_color = locked ? kNodeLockedBorder
                : (is_active || maxed) ? kReady : kAccent;
            DrawRectangle(text_x, bar_y, fill_width, bar_height, bar_color);
        }
    }

    EndScissorMode();

    if (selected_ >= 0 && selected_ < row_count) {
        const skill_def& def = defs[selected_];
        const int detail_top = int(l.viewport.y + l.viewport.height)
            + ui_scaled(6, s, 2);
        const int detail_y = detail_top
            + (l.detail_height - detail_font) / 2;
        const int detail_x = x + l.padding;
        const int detail_right = x + width - l.padding - 2;
        const bool locked = !skill_prerequisites_met(skills, selected_);
        const int level = skill_level(skills, selected_);

        char right[128];
        Color right_color = kMuted;
        if (locked) {
            for (int p = 0; p < def.prereq_count; p++) {
                const skill_prerequisite& req = def.prereqs[p];
                if (skill_level(skills, req.skill) < req.level) {
                    if (req.skill >= 0 && req.skill < row_count) {
                        snprintf(right, sizeof(right),
                                 "REQUIRES %s LV %d",
                                 defs[req.skill].name, req.level);
                    } else {
                        snprintf(right, sizeof(right), "LOCKED");
                    }
                    break;
                }
            }
        } else if (level >= kSkillMaxLevel) {
            snprintf(right, sizeof(right), "MAX LEVEL");
            right_color = kReady;
        } else {
            snprintf(right, sizeof(right), "LV %d / %d",
                     level, kSkillMaxLevel);
            right_color = kText;
        }
        const int right_width = right[0] != '\0'
            ? MeasureText(right, detail_font) + ui_scaled(10, s, 6)
            : 0;
        if (right[0] != '\0') {
            draw_right(right, detail_right, detail_y, detail_font,
                       right_color);
        }
        char left[192];
        snprintf(left, sizeof(left), "%s  -  %s",
                 def.name, def.description);
        draw_fit_text(left, detail_x, detail_y,
                      std::max(detail_right - detail_x - right_width, 20),
                      detail_font, 8, locked ? kMuted : kText);
    }

    bool can_act = false;
    char action_label[96];
    snprintf(action_label, sizeof(action_label), "TRAIN");
    int selected_queue_levels = 0;
    if (selected_ >= 0 && selected_ < row_count) {
        selected_queue_levels = skill_queued_levels(skills, selected_);
    }
    if (selected_ < 0 || selected_ >= row_count) {
        snprintf(action_label, sizeof(action_label), "SELECT SKILL");
    } else if (skill_level(skills, selected_) >= kSkillMaxLevel) {
        snprintf(action_label, sizeof(action_label), "MAX LEVEL");
    } else if (!skill_prerequisites_met(skills, selected_)) {
        const skill_def& def = defs[selected_];
        for (int p = 0; p < def.prereq_count; p++) {
            const skill_prerequisite& req = def.prereqs[p];
            if (skill_level(skills, req.skill) < req.level) {
                if (req.skill >= 0 && req.skill < row_count) {
                    snprintf(action_label, sizeof(action_label),
                             "REQUIRES %s LV %d",
                             defs[req.skill].name, req.level);
                } else {
                    snprintf(action_label, sizeof(action_label), "LOCKED");
                }
                break;
            }
        }
    } else if (active < 0) {
        if (skill_can_train(skills, selected_)) {
            snprintf(action_label, sizeof(action_label), "TRAIN LV %d",
                     skill_level(skills, selected_) + 1);
            can_act = true;
        }
    } else if (skill_can_queue_more(skills, selected_)) {
        snprintf(action_label, sizeof(action_label), "QUEUE LV %d",
                 skill_next_queued_level(skills, selected_));
        can_act = true;
    } else if (selected_ == active) {
        snprintf(action_label, sizeof(action_label), "TRAINING");
    } else {
        snprintf(action_label, sizeof(action_label), "MAX QUEUED");
    }
    const int button_font = ui_scaled(15, s, 11);
    draw_button(l.action, action_label, can_act,
                CheckCollisionPointRec(mouse, l.action), button_font);

    char dequeue_label[48];
    if (selected_queue_levels > 0 && selected_ >= 0 && selected_ < row_count) {
        const int last_level = skill_level(skills, selected_)
            + (selected_ == active ? 1 : 0) + selected_queue_levels;
        snprintf(dequeue_label, sizeof(dequeue_label), "REMOVE LV %d",
                 last_level);
    } else {
        snprintf(dequeue_label, sizeof(dequeue_label), "NO QUEUE");
    }
    draw_button(l.dequeue, dequeue_label, selected_queue_levels > 0,
                CheckCollisionPointRec(mouse, l.dequeue),
                ui_scaled(13, s, 10));
}
