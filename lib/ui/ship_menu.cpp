#include <raylib.h>
#include <raymath.h>

#include "ui/ship_menu.hpp"

namespace {

constexpr float kWidth = 180.0f;
constexpr float kRowHeight = 30.0f;
constexpr float kPadding = 4.0f;
constexpr int kFontSize = 13;

const char* kLabels[] = {
    "APPROACH",
    "ORBIT",
    "KEEP AT RANGE",
    "ALIGN TO",
};

const char* kWreckLabels[] = {
    "APPROACH",
    "LOOT",
    "SALVAGE",
};

const char* kContainerLabels[] = {
    "APPROACH",
    "HACK",
};

const Color kBackground { 8, 12, 18, 240 };
const Color kBorder { 0, 221, 255, 120 };
const Color kHover { 20, 30, 42, 240 };
const Color kText { 200, 210, 220, 255 };
const Color kShadow { 0, 0, 0, 120 };

int option_count(target_kind kind, bool wreck_has_cargo) {
    if (kind == target_kind::wreck) {
        return wreck_has_cargo ? 3 : 2;
    }
    if (kind == target_kind::container) {
        return 2;
    }
    return 4;
}

const char* label_for(target_kind kind, bool wreck_has_cargo, int index) {
    if (kind == target_kind::wreck) {
        if (!wreck_has_cargo) {
            return index == 0 ? "APPROACH" : "SALVAGE";
        }
        return kWreckLabels[index];
    }
    if (kind == target_kind::container) {
        return kContainerLabels[index];
    }
    return kLabels[index];
}

int option_at(const Rectangle& bounds, Vector2 point, int count) {
    if (point.x < bounds.x || point.x > bounds.x + bounds.width) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        const float top = bounds.y + kPadding + i * kRowHeight;
        if (point.y >= top && point.y <= top + kRowHeight) {
            return i;
        }
    }
    return -1;
}

}

void ship_menu::open(Vector2 mouse, int width, int height, target_kind kind,
                     bool wreck_has_cargo) {
    kind_ = kind;
    wreck_has_cargo_ = wreck_has_cargo;
    const float menu_height =
        option_count(kind_, wreck_has_cargo_) * kRowHeight + 2.0f * kPadding;
    float x = mouse.x + 12.0f;
    float y = mouse.y + 12.0f;

    if (x + kWidth > float(width) - 8.0f) {
        x = mouse.x - kWidth - 12.0f;
    }
    if (y + menu_height > float(height) - 8.0f) {
        y = mouse.y - menu_height - 12.0f;
    }

    bounds_ = {
        Clamp(x, 8.0f, float(width) - kWidth - 8.0f),
        Clamp(y, 8.0f, float(height) - menu_height - 8.0f),
        kWidth,
        menu_height
    };
    visible_ = true;
    pressed_ = -1;
}

void ship_menu::close() {
    visible_ = false;
    pressed_ = -1;
}

bool ship_menu::visible() const {
    return visible_;
}

bool ship_menu::on_escape() {
    if (!visible_) {
        return false;
    }
    close();
    return true;
}

bool ship_menu::on_right_click() {
    if (!visible_) {
        return false;
    }
    close();
    return true;
}

ship_action ship_menu::update() {
    if (!visible_) {
        return ship_action::none;
    }

    const Vector2 mouse = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (!CheckCollisionPointRec(mouse, bounds_)) {
            close();
            return ship_action::none;
        }
        pressed_ = option_at(
            bounds_, mouse, option_count(kind_, wreck_has_cargo_));
        return ship_action::none;
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return ship_action::none;
    }

    const int released =
        option_at(bounds_, mouse, option_count(kind_, wreck_has_cargo_));
    const int pressed = pressed_;
    pressed_ = -1;

    if (pressed < 0) {
        return ship_action::none;
    }

    close();
    if (released != pressed) {
        return ship_action::none;
    }

    if (kind_ == target_kind::wreck) {
        if (!wreck_has_cargo_) {
            return pressed == 0 ? ship_action::approach
                                : ship_action::salvage;
        }
        switch (pressed) {
        case 0: return ship_action::approach;
        case 1: return ship_action::loot;
        default: return ship_action::salvage;
        }
    }
    if (kind_ == target_kind::container) {
        return pressed == 0 ? ship_action::approach : ship_action::hack;
    }
    switch (pressed) {
    case 0: return ship_action::approach;
    case 1: return ship_action::orbit;
    case 2: return ship_action::keep_at_range;
    default: return ship_action::align_to;
    }
}

void ship_menu::draw() const {
    if (!visible_) {
        return;
    }

    const Vector2 mouse = GetMousePosition();
    const int hovered =
        option_at(bounds_, mouse, option_count(kind_, wreck_has_cargo_));

    DrawRectangle(int(bounds_.x) + 2, int(bounds_.y) + 2,
                  int(bounds_.width), int(bounds_.height), kShadow);
    DrawRectangleRec(bounds_, kBackground);
    DrawRectangleLinesEx(bounds_, 1.0f, kBorder);

    for (int i = 0; i < option_count(kind_, wreck_has_cargo_); i++) {
        const Rectangle row {
            bounds_.x + 1.0f,
            bounds_.y + kPadding + i * kRowHeight,
            bounds_.width - 2.0f,
            kRowHeight
        };
        if (i == hovered) {
            DrawRectangleRec(row, kHover);
        }

        const char* label = label_for(kind_, wreck_has_cargo_, i);
        const int text_width = MeasureText(label, kFontSize);
        DrawText(label,
                 int(row.x + (row.width - text_width) * 0.5f),
                 int(row.y + (row.height - kFontSize) * 0.5f),
                 kFontSize,
                 i == hovered ? WHITE : kText);
    }
}
