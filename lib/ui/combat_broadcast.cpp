#include "ui/combat_broadcast.hpp"

#include <raylib.h>
#include <raymath.h>

#include <cstdio>
#include <cstring>

#include "combat/combat_feed.hpp"
#include "combat/weapon_def.hpp"
#include "ship/ship.hpp"
#include "ui/relation_style.hpp"

namespace {

constexpr int kTop = 26;
constexpr int kFontSize = 16;
constexpr int kLineHeight = 21;

const Color kShadow { 0, 0, 0, 150 };

const char* ship_name(const ship* unit) {
    return unit ? unit->ship_class().name : "Unknown";
}

int text_width(const char* text) {
    return MeasureText(text, kFontSize);
}

} // namespace

void combat_broadcast::draw(int window_width, int,
                            const combat_feed& feed) const {
    const ship* player = feed.player();
    if (!player) {
        return;
    }

    int y = kTop;
    for (const combat_line& line : feed.lines()) {
        const char* weapon = line.weapon ? line.weapon->name : "Weapon";
        const bool incoming = line.victim == player;

        char text[256];
        if (incoming) {
            snprintf(text, sizeof(text), "%s's %s %s you, doing %.1f damage.",
                     ship_name(line.attacker), weapon,
                     hit_quality_verb(line.quality), line.damage);
        } else {
            snprintf(text, sizeof(text), "Your %s %s %s, doing %.1f damage.",
                     weapon, hit_quality_verb(line.quality),
                     ship_name(line.victim), line.damage);
        }

        if (line.count > 1) {
            const size_t used = strlen(text);
            snprintf(text + used, sizeof(text) - used, " (x%d)", line.count);
        }

        const float fade = Clamp(
            (combat_feed::kLineLifetime - line.age) / combat_feed::kFadeSeconds,
            0.0f, 1.0f);
        Color color = relation_color(
            incoming ? ship_relation::hostile : ship_relation::friendly);
        color.a = static_cast<unsigned char>(color.a * fade);
        Color shadow = kShadow;
        shadow.a = static_cast<unsigned char>(shadow.a * fade);

        const int x = (window_width - text_width(text)) / 2;
        DrawText(text, x + 1, y + 1, kFontSize, shadow);
        DrawText(text, x, y, kFontSize, color);

        y += kLineHeight;
    }
}
