#include "ui/relation_style.hpp"

Color relation_color(ship_relation relation) {
    switch (relation) {
    case ship_relation::friendly: return Color { 120, 190, 255, 255 };
    case ship_relation::neutral: return Color { 205, 214, 224, 255 };
    default: return Color { 255, 106, 90, 255 };
    }
}

const char* relation_label(ship_relation relation) {
    switch (relation) {
    case ship_relation::friendly: return "FRIENDLY";
    case ship_relation::neutral: return "NEUTRAL";
    default: return "HOSTILE";
    }
}
