#include "ui/star_map.hpp"

#include <raymath.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "scenes/warp_path.hpp"
#include "utils/units.hpp"

namespace {

constexpr int kHeaderHeight = 46;
constexpr int kInfoPanelWidth = 312;
constexpr int kInfoPanelHeight = 150;
constexpr int kInfoPanelMargin = 24;
constexpr float kMinScale = 0.012f;
constexpr float kMaxScale = 2.0f;
constexpr float kSystemThreshold = 0.06f;
constexpr float kZoomStep = 1.35f;
constexpr float kGridRadius = 320.0f;
constexpr float kGridSpacing = 10.0f;

const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kText { 205, 216, 228, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kHostile { 255, 96, 86, 255 };
const Color kFriendly { 120, 190, 255, 255 };
const Color kCelestial { 150, 190, 230, 255 };
const Color kStar { 255, 196, 158, 255 };
const Color kSignal { 120, 255, 180, 255 };
const Color kAnomaly { 255, 196, 90, 255 };
const Color kPanel { 8, 12, 18, 228 };

Rectangle info_panel_rect(int height) {
    return Rectangle {
        float(kInfoPanelMargin), float(height - kInfoPanelHeight - kInfoPanelMargin),
        float(kInfoPanelWidth), float(kInfoPanelHeight)
    };
}

Rectangle info_warp_button(int height) {
    return Rectangle {
        float(kInfoPanelMargin + 12),
        float(height - kInfoPanelHeight - kInfoPanelMargin + 110),
        float(kInfoPanelWidth - 24), 28.0f
    };
}

Color with_alpha(Color color, float alpha) {
    color.a = static_cast<unsigned char>(Clamp(alpha, 0.0f, 1.0f) * color.a);
    return color;
}

const char* type_label(map_marker_kind kind) {
    switch (kind) {
    case map_marker_kind::player: return "PLAYER SHIP";
    case map_marker_kind::hostile: return "HOSTILE";
    case map_marker_kind::friendly: return "FRIENDLY";
    case map_marker_kind::station: return "STATION";
    case map_marker_kind::gate: return "STARGATE";
    case map_marker_kind::planet: return "PLANET";
    case map_marker_kind::star: return "STAR";
    case map_marker_kind::signal: return "SIGNAL";
    case map_marker_kind::anomaly: return "ANOMALY";
    default: return "GRID / SITE";
    }
}

float nice_number(float value) {
    if (value <= 0.0f) {
        return 1.0f;
    }
    const float decade = powf(10.0f, floorf(log10f(value)));
    const float base = value / decade;
    float multiplier = 1.0f;
    if (base >= 5.0f) {
        multiplier = 5.0f;
    } else if (base >= 2.0f) {
        multiplier = 2.0f;
    }
    return multiplier * decade;
}

void draw_diamond(float x, float y, float radius, Color color) {
    const Vector2 top { x, y - radius };
    const Vector2 right { x + radius, y };
    const Vector2 bottom { x, y + radius };
    const Vector2 left { x - radius, y };
    DrawLineEx(top, right, 1.0f, color);
    DrawLineEx(right, bottom, 1.0f, color);
    DrawLineEx(bottom, left, 1.0f, color);
    DrawLineEx(left, top, 1.0f, color);
}

void draw_bracket(float x, float y, float half, Color color) {
    constexpr float kArm = 5.0f;
    DrawLineEx({ x - half, y - half }, { x - half + kArm, y - half }, 1.0f, color);
    DrawLineEx({ x - half, y - half }, { x - half, y - half + kArm }, 1.0f, color);
    DrawLineEx({ x + half, y - half }, { x + half - kArm, y - half }, 1.0f, color);
    DrawLineEx({ x + half, y - half }, { x + half, y - half + kArm }, 1.0f, color);
    DrawLineEx({ x - half, y + half }, { x - half + kArm, y + half }, 1.0f, color);
    DrawLineEx({ x - half, y + half }, { x - half, y + half - kArm }, 1.0f, color);
    DrawLineEx({ x + half, y + half }, { x + half - kArm, y + half }, 1.0f, color);
    DrawLineEx({ x + half, y + half }, { x + half, y + half - kArm }, 1.0f, color);
}

void format_distance(char* out, size_t size, float units) {
    const float km = units_to_km(units);
    if (km < 10.0f) {
        snprintf(out, size, "%.2f km", km);
    } else {
        snprintf(out, size, "%.0f km", km);
    }
}

void format_au(char* out, size_t size, float au) {
    if (au >= 1000.0f) {
        snprintf(out, size, "%.2f LY", double(au) / kAuPerLy);
    } else if (au >= 10.0f) {
        snprintf(out, size, "%.0f AU", au);
    } else if (au >= 1.0f) {
        snprintf(out, size, "%.1f AU", au);
    } else {
        snprintf(out, size, "%.2f AU", au);
    }
}

}

star_map::star_map() = default;

void star_map::open(const std::vector<map_marker>& markers, const Vector3& focus,
                    const char* system_name, const char* site_name) {
    visible_ = true;
    markers_ = markers;
    center_ = Vector2 { focus.x, focus.z };
    player_position_ = center_;
    scale_ = 1.0f;
    time_ = 0.0f;
    selected_ = -1;
    pressed_ = false;
    dragging_ = false;
    press_warp_ = false;
    press_marker_ = -1;

    system_name_ = system_name ? system_name : "KEPLER";
    site_name_ = site_name ? site_name : "GRID";

    for (const map_marker& marker : markers_) {
        if (marker.kind == map_marker_kind::player) {
            player_position_ = Vector2 { marker.position.x, marker.position.z };
            break;
        }
    }
}

void star_map::close() {
    visible_ = false;
    pressed_ = false;
    dragging_ = false;
    press_warp_ = false;
    press_marker_ = -1;
}

bool star_map::on_escape() {
    if (!visible_) {
        return false;
    }
    close();
    return true;
}

bool star_map::system_view() const {
    return scale_ < kSystemThreshold;
}

float star_map::grid_alpha() const {
    return Clamp((scale_ - kSystemThreshold) / (0.22f - kSystemThreshold),
                 0.0f, 1.0f);
}

float star_map::system_alpha() const {
    return Clamp((0.22f - scale_) / (0.22f - kSystemThreshold), 0.0f, 1.0f);
}

float star_map::marker_alpha(const map_marker& marker) const {
    switch (marker.kind) {
    case map_marker_kind::player:
    case map_marker_kind::hostile:
    case map_marker_kind::friendly:
        return grid_alpha();
    case map_marker_kind::site:
    case map_marker_kind::signal:
    case map_marker_kind::anomaly:
        return system_alpha();
    default:
        return 1.0f;
    }
}

bool star_map::marker_warpable(const map_marker& marker) const {
    return marker.warpable
        || marker.kind == map_marker_kind::site
        || marker.kind == map_marker_kind::anomaly
        || (marker.kind == map_marker_kind::signal
            && marker.signal_index >= 0);
}

Vector2 star_map::world_to_screen(const Vector2& world, int width, int height) const {
    return {
        width * 0.5f + (world.x - center_.x) * scale_,
        height * 0.5f + (world.y - center_.y) * scale_
    };
}

Vector2 star_map::screen_to_world(const Vector2& screen, int width, int height) const {
    return {
        center_.x + (screen.x - width * 0.5f) / scale_,
        center_.y + (screen.y - height * 0.5f) / scale_
    };
}

Vector2 star_map::marker_screen(const map_marker& marker, int width, int height) const {
    return world_to_screen(Vector2 { marker.position.x, marker.position.z },
                           width, height);
}

int star_map::marker_at(const Vector2& mouse, int width, int height) const {
    for (int i = static_cast<int>(markers_.size()) - 1; i >= 0; i--) {
        if (marker_alpha(markers_[i]) <= 0.02f) {
            continue;
        }
        const Vector2 screen = marker_screen(markers_[i], width, height);
        if (Vector2Distance(mouse, screen) <= 14.0f) {
            return i;
        }
    }

    // The current site diamond in the system view stands in for the player
    // marker, which is hidden at that zoom.
    if (system_alpha() > 0.05f) {
        for (int i = 0; i < static_cast<int>(markers_.size()); i++) {
            if (markers_[i].kind != map_marker_kind::player) {
                continue;
            }
            const Vector2 screen = marker_screen(markers_[i], width, height);
            if (Vector2Distance(mouse, screen) <= 16.0f) {
                return i;
            }
        }
    }

    return -1;
}

const map_marker* star_map::first_of(map_marker_kind kind) const {
    for (const map_marker& marker : markers_) {
        if (marker.kind == kind) {
            return &marker;
        }
    }
    return nullptr;
}

float star_map::marker_distance(float x, float z) const {
    const float dx = x - player_position_.x;
    const float dz = z - player_position_.y;
    return sqrtf(dx * dx + dz * dz);
}

star_map_result star_map::update_input(int width, int height) {
    star_map_result result;
    if (!visible_) {
        return result;
    }

    time_ += GetFrameTime();

    const Vector2 mouse = GetMousePosition();

    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        const Vector2 anchor = screen_to_world(mouse, width, height);
        scale_ = Clamp(scale_ * powf(kZoomStep, wheel), kMinScale, kMaxScale);
        const Vector2 moved = screen_to_world(mouse, width, height);
        center_.x += anchor.x - moved.x;
        center_.y += anchor.y - moved.y;
    }

    const bool selected_warpable =
        selected_ >= 0 && selected_ < static_cast<int>(markers_.size())
        && marker_warpable(markers_[selected_]);
    const Rectangle warp_button = info_warp_button(height);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        press_warp_ = false;
        if (selected_warpable && CheckCollisionPointRec(mouse, warp_button)) {
            press_warp_ = true;
        } else {
            pressed_ = true;
            dragging_ = false;
            press_mouse_ = mouse;
            press_center_ = center_;
            press_marker_ = marker_at(mouse, width, height);
        }
    }

    if (pressed_ && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        if (Vector2Distance(mouse, press_mouse_) > 4.0f) {
            dragging_ = true;
        }
        if (dragging_) {
            const Vector2 delta = Vector2Scale(
                Vector2Subtract(mouse, press_mouse_), 1.0f / scale_);
            center_ = Vector2Subtract(press_center_, delta);
            center_.x = Clamp(center_.x, -60000.0f, 60000.0f);
            center_.y = Clamp(center_.y, -60000.0f, 60000.0f);
        }
    }

    if (pressed_ && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        if (!dragging_) {
            selected_ = press_marker_;
        }
        pressed_ = false;
        dragging_ = false;
        press_marker_ = -1;
    }

    if (press_warp_ && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        if (selected_warpable && CheckCollisionPointRec(mouse, warp_button)) {
            const map_marker& marker = markers_[selected_];
            if (marker.kind == map_marker_kind::signal) {
                result.action = star_map_action::warp_signal;
                result.signal_index = marker.signal_index;
            } else if (marker.kind == map_marker_kind::site
                       || marker.kind == map_marker_kind::anomaly
                       || (marker.kind == map_marker_kind::gate
                           && marker.warpable)) {
                result.action = star_map_action::warp_site;
                result.destination = marker.destination;
            }
        }
        press_warp_ = false;
    }
    return result;
}

void star_map::draw(int width, int height) const {
    if (!visible_) {
        return;
    }

    DrawRectangle(0, 0, width, height, Color { 4, 7, 11, 255 });

    for (int i = 0; i < 180; i++) {
        const unsigned int hash = static_cast<unsigned int>(i) * 2654435761u;
        const int x = 24 + static_cast<int>(hash % static_cast<unsigned int>(width - 48));
        const int y = kHeaderHeight + 8
            + static_cast<int>((hash >> 8)
                               % static_cast<unsigned int>(height - kHeaderHeight - 16));
        const int size = 1 + static_cast<int>((hash >> 16) % 2u);
        DrawRectangle(x, y, size, size,
                      Color { 140, 170, 205,
                              static_cast<unsigned char>(22 + (hash >> 20) % 34u) });
    }

    BeginScissorMode(0, kHeaderHeight, width, height - kHeaderHeight);
    draw_system_layer(width, height, system_alpha());
    draw_grid_layer(width, height, grid_alpha());
    draw_markers(width, height);
    EndScissorMode();

    draw_header(width, height);
    draw_info_panel(width, height);
    draw_scale_bar(width, height);
}

void star_map::draw_grid_layer(int width, int height, float alpha) const {
    if (alpha <= 0.01f) {
        return;
    }

    const Vector2 center = world_to_screen(player_position_, width, height);
    const float max_radius = kGridRadius * scale_;
    if (max_radius < 4.0f) {
        return;
    }

    for (float r = kGridSpacing; r <= kGridRadius; r += kGridSpacing) {
        const float t = r / kGridRadius;
        float fade = 1.0f;
        if (t > 0.75f) {
            fade = (1.0f - t) / 0.25f;
        }
        const bool major = fmodf(r, kGridSpacing * 5.0f) < 0.001f;
        const float line_alpha = (major ? 0.30f : 0.11f) * alpha * fade;
        DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                        r * scale_, with_alpha(kAccent, line_alpha));
    }

    for (int i = 0; i < 24; i++) {
        const float angle = static_cast<float>(i) * 15.0f * DEG2RAD;
        const Vector2 dir { sinf(angle), -cosf(angle) };
        const Vector2 inner = Vector2Add(
            center, Vector2Scale(dir, kGridSpacing * 0.5f * scale_));
        const Vector2 outer = Vector2Add(
            center, Vector2Scale(dir, kGridRadius * scale_));
        DrawLineEx(inner, outer, 1.0f, with_alpha(kAccent, 0.10f * alpha));
    }

    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                    max_radius, with_alpha(kAccent, 0.35f * alpha));
}

void star_map::draw_system_layer(int width, int height, float alpha) const {
    if (alpha <= 0.01f) {
        return;
    }

    const map_marker* star = first_of(map_marker_kind::star);
    if (!star) {
        return;
    }

    const Vector2 star_screen = marker_screen(*star, width, height);
    const float pulse = 1.0f + 0.04f * sinf(time_ * 1.5f);
    DrawCircleGradient(static_cast<int>(star_screen.x), static_cast<int>(star_screen.y),
                       48.0f * pulse, with_alpha(kStar, 0.22f * alpha), BLANK);

    const Vector2 star_world { star->position.x, star->position.z };
    for (const map_marker& marker : markers_) {
        if (marker.kind != map_marker_kind::planet) {
            continue;
        }
        const Vector2 planet_world { marker.position.x, marker.position.z };
        const float radius = Vector2Distance(star_world, planet_world) * scale_;
        if (radius > 4.0f) {
            DrawCircleLines(static_cast<int>(star_screen.x),
                            static_cast<int>(star_screen.y), radius,
                            with_alpha(kCelestial, 0.20f * alpha));
        }
    }

    const Vector2 site_center = world_to_screen(player_position_, width, height);
    for (const map_marker& marker : markers_) {
        if (marker.kind != map_marker_kind::site
            && marker.kind != map_marker_kind::signal
            && marker.kind != map_marker_kind::anomaly) {
            continue;
        }
        const Vector2 site_screen = marker_screen(marker, width, height);
        if (Vector2Distance(site_center, site_screen) < 24.0f) {
            continue;
        }
        DrawLineEx(site_center, site_screen, 1.0f, with_alpha(kAccent, 0.35f * alpha));

        const Vector2 middle = Vector2Lerp(site_center, site_screen, 0.5f);
        if (alpha > 0.35f && marker.distance_au > 0.0f) {
            char label[32];
            format_au(label, sizeof(label), marker.distance_au);
            DrawText(label, static_cast<int>(middle.x) + 6,
                     static_cast<int>(middle.y) - 12, 10,
                     with_alpha(kAccent, 0.8f * alpha));
        }
    }
}

void star_map::draw_markers(int width, int height) const {
    const float grid = grid_alpha();
    const float system = system_alpha();
    const Vector2 mouse = GetMousePosition();
    const int hovered = marker_at(mouse, width, height);

    for (int i = 0; i < static_cast<int>(markers_.size()); i++) {
        const map_marker& marker = markers_[i];
        const Vector2 screen = marker_screen(marker, width, height);

        const float alpha = marker_alpha(marker);
        Color color = kText;
        switch (marker.kind) {
        case map_marker_kind::player:
            color = kAccent;
            break;
        case map_marker_kind::hostile:
            color = kHostile;
            break;
        case map_marker_kind::friendly:
            color = kFriendly;
            break;
        case map_marker_kind::station:
            color = kCelestial;
            break;
        case map_marker_kind::gate:
            color = kAccent;
            break;
        case map_marker_kind::planet:
            color = kCelestial;
            break;
        case map_marker_kind::star:
            color = kStar;
            break;
        case map_marker_kind::site:
            color = kAccent;
            break;
        case map_marker_kind::signal:
            color = kSignal;
            break;
        case map_marker_kind::anomaly:
            color = kAnomaly;
            break;
        }

        if (alpha <= 0.02f) {
            continue;
        }
        if (screen.x < -40.0f || screen.x > width + 40.0f
            || screen.y < kHeaderHeight - 40.0f || screen.y > height + 40.0f) {
            continue;
        }

        switch (marker.kind) {
        case map_marker_kind::player: {
            draw_diamond(screen.x, screen.y, 7.0f, with_alpha(color, alpha));
            const float yaw = marker.yaw_deg * DEG2RAD;
            const Vector2 heading { -sinf(yaw), -cosf(yaw) };
            DrawLineEx(screen, Vector2Add(screen, Vector2Scale(heading, 15.0f)),
                       1.5f, with_alpha(color, alpha));
            break;
        }
        case map_marker_kind::hostile:
        case map_marker_kind::friendly:
            draw_bracket(screen.x, screen.y, 6.0f, with_alpha(color, alpha));
            break;
        case map_marker_kind::station:
            DrawRectangleLines(static_cast<int>(screen.x) - 6,
                               static_cast<int>(screen.y) - 6, 12, 12,
                               with_alpha(color, alpha));
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       2.0f, with_alpha(color, alpha));
            break;
        case map_marker_kind::gate:
            DrawRectangleLines(static_cast<int>(screen.x) - 7,
                               static_cast<int>(screen.y) - 7, 14, 14,
                               with_alpha(color, alpha));
            DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y),
                            4.0f, with_alpha(color, alpha));
            break;
        case map_marker_kind::planet:
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       5.0f, with_alpha(color, alpha));
            DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y),
                            8.0f, with_alpha(color, 0.35f * alpha));
            break;
        case map_marker_kind::star:
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       6.0f, with_alpha(Color { 255, 226, 200, 255 }, alpha));
            break;
        case map_marker_kind::site:
            draw_diamond(screen.x, screen.y, 8.0f, with_alpha(color, alpha));
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       2.0f, with_alpha(color, alpha));
            break;
        case map_marker_kind::signal:
            draw_diamond(screen.x, screen.y, 8.0f, with_alpha(color, alpha));
            DrawCircleLines(static_cast<int>(screen.x),
                            static_cast<int>(screen.y), 4.0f,
                            with_alpha(color, alpha));
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       2.0f, with_alpha(color, alpha));
            break;
        case map_marker_kind::anomaly:
            draw_diamond(screen.x, screen.y, 8.0f, with_alpha(color, alpha));
            draw_diamond(screen.x, screen.y, 4.0f, with_alpha(color, alpha));
            DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                       2.0f, with_alpha(color, alpha));
            break;
        }

        if (i == selected_) {
            draw_bracket(screen.x, screen.y, 13.0f, with_alpha(WHITE, 0.9f));
        } else if (i == hovered) {
            draw_bracket(screen.x, screen.y, 11.0f, with_alpha(color, 0.7f));
        }

        const bool label_visible =
            (marker.kind == map_marker_kind::player && grid > 0.2f)
            || (marker.kind == map_marker_kind::hostile && grid > 0.35f)
            || ((marker.kind == map_marker_kind::site
                 || marker.kind == map_marker_kind::signal
                 || marker.kind == map_marker_kind::anomaly) && system > 0.3f)
            || ((marker.kind == map_marker_kind::planet
                 || marker.kind == map_marker_kind::station
                 || marker.kind == map_marker_kind::gate
                 || marker.kind == map_marker_kind::star) && system > 0.25f)
            || i == selected_ || i == hovered;

        if (label_visible && marker.label && marker.label[0] != '\0') {
            DrawText(marker.label, static_cast<int>(screen.x) + 12,
                     static_cast<int>(screen.y) - 7, 10,
                     with_alpha(color, 0.85f * alpha));
        }
    }

    if (system > 0.05f) {
        const Vector2 site_screen = world_to_screen(player_position_, width, height);
        const float pulse = 13.0f + 1.5f * sinf(time_ * 2.0f);
        draw_diamond(site_screen.x, site_screen.y, pulse,
                     with_alpha(kAccent, 0.9f * system));
        std::string label = site_name_ + " / CURRENT";
        DrawText(label.c_str(), static_cast<int>(site_screen.x) + 18,
                 static_cast<int>(site_screen.y) + 6, 11,
                 with_alpha(kAccent, 0.9f * system));

        if (selected_ >= 0 && selected_ < static_cast<int>(markers_.size())
            && markers_[selected_].kind == map_marker_kind::player) {
            draw_bracket(site_screen.x, site_screen.y, 17.0f,
                         with_alpha(WHITE, 0.9f));
        }
    }
}

void star_map::draw_header(int width, int height) const {
    (void)height;

    DrawRectangle(0, 0, width, kHeaderHeight, Color { 7, 11, 16, 238 });
    DrawLine(0, kHeaderHeight - 1, width, kHeaderHeight - 1,
             with_alpha(kAccent, 0.35f));

    DrawText(system_name_.c_str(), 24, 8, 10, kMuted);
    DrawText(system_view() ? "SYSTEM MAP" : "GRID MAP", 24, 20, 20, kText);

    const char* hint = "DRAG  PAN     WHEEL  ZOOM     M / ESC  CLOSE";
    DrawText(hint, width - 24 - MeasureText(hint, 11), 10, 11, kMuted);

    std::string site = "SITE  " + site_name_;
    DrawText(site.c_str(), width - 24 - MeasureText(site.c_str(), 11), 26, 11,
             kAccent);
}

void star_map::draw_info_panel(int width, int height) const {
    (void)width;

    const Rectangle panel = info_panel_rect(height);
    const int x = int(panel.x);
    const int y = int(panel.y);

    DrawRectangleRec(panel, kPanel);
    DrawRectangleLinesEx(panel, 1.0f, with_alpha(kAccent, 0.4f));

    DrawText("SELECTED", x + 12, y + 10, 10, kMuted);

    if (selected_ < 0 || selected_ >= static_cast<int>(markers_.size())) {
        DrawText("CLICK A MARKER FOR DETAILS", x + 12, y + 40, 11, kMuted);
        return;
    }

    const map_marker& marker = markers_[selected_];
    DrawText(marker.label, x + 12, y + 26, 18, kText);
    DrawText(type_label(marker.kind), x + 12, y + 52, 10, kMuted);

    if (marker.kind == map_marker_kind::player) {
        DrawText("CURRENT SITE", x + 12, y + 68, 10, kAccent);
    } else if (marker.kind == map_marker_kind::signal) {
        DrawText("SIGNAL CONTACT", x + 12, y + 68, 10, kSignal);
    } else if (marker.kind == map_marker_kind::anomaly) {
        DrawText("ANOMALY CONTACT", x + 12, y + 68, 10, kAnomaly);
    }

    char distance[48];
    if (marker.kind == map_marker_kind::star
        || marker.kind == map_marker_kind::planet) {
        // Stars and planets are only parked at a render distance (3000 units,
        // etc.) so the scene can draw them; reporting that as a range would
        // read as "30 km to the star".
        snprintf(distance, sizeof(distance), "DIST   --");
    } else if ((marker.kind == map_marker_kind::site
                || marker.kind == map_marker_kind::signal
                || marker.kind == map_marker_kind::anomaly)
               && marker.distance_au > 0.0f) {
        char au[32];
        format_au(au, sizeof(au), marker.distance_au);
        snprintf(distance, sizeof(distance), "DIST   %s", au);
    } else {
        char km[32];
        format_distance(km, sizeof(km),
                        marker_distance(marker.position.x, marker.position.z));
        snprintf(distance, sizeof(distance), "DIST   %s", km);
    }
    DrawText(distance, x + 12, y + 90, 12, kAccent);

    if (marker_warpable(marker)) {
        const Rectangle button = info_warp_button(height);
        const Vector2 mouse = GetMousePosition();
        const bool hovered = CheckCollisionPointRec(mouse, button);
        DrawRectangleRec(button, hovered
            ? Color { 0, 221, 255, 45 }
            : Color { 12, 18, 26, 230 });
        DrawRectangleLinesEx(button, 1.0f,
                             hovered ? kAccent : with_alpha(kAccent, 0.43f));
        const int font = 13;
        const int text_width = MeasureText("WARP TO", font);
        DrawText("WARP TO",
                 int(button.x + (button.width - text_width) * 0.5f),
                 int(button.y + (button.height - font) * 0.5f),
                 font, hovered ? WHITE : kText);
    }
}

void star_map::draw_scale_bar(int width, int height) const {
    constexpr int kMaxBar = 140;
    const int x = width - 24 - kMaxBar;
    const int y = height - 38;

    const float world_units = kMaxBar / scale_;
    float value = 0.0f;
    float pixels = 0.0f;
    char label[48];

    // The system view spreads the sites on a compass rose, not at their real
    // AU distances, so it has no linear scale to report.
    if (system_view()) {
        DrawText("SCHEMATIC", x + kMaxBar - MeasureText("SCHEMATIC", 10),
                 y + 8, 10, kMuted);
        return;
    }

    value = nice_number(world_units / kUnitsPerKm);
    pixels = value * kUnitsPerKm * scale_;
    if (value < 1.0f) {
        snprintf(label, sizeof(label), "%.2f km", value);
    } else {
        snprintf(label, sizeof(label), "%.0f km", value);
    }

    DrawText(label, x, y - 16, 10, kMuted);
    DrawLineEx({ float(x), float(y) }, { float(x + pixels), float(y) },
               1.0f, kAccent);
    DrawLineEx({ float(x), float(y - 4) }, { float(x), float(y + 4) },
               1.0f, kAccent);
    DrawLineEx({ float(x + pixels), float(y - 4) },
               { float(x + pixels), float(y + 4) }, 1.0f, kAccent);

    DrawText("GRID", x + kMaxBar - MeasureText("GRID", 10), y + 8, 10, kMuted);
}
