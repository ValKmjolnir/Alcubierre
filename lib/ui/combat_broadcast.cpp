#include "ui/combat_broadcast.hpp"

#include <raylib.h>
#include <raymath.h>

#include <cstdio>
#include <cstring>

#include "combat/combat_feed.hpp"
#include "combat/weapon_def.hpp"
#include "ship/ship.hpp"
#include "ui/relation_style.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr int kTop = 26;
constexpr int kFontSize = 16;
constexpr int kLineHeight = 21;

const Color kShadow { 0, 0, 0, 150 };

const char* ship_name(const ship* unit) {
    return unit ? unit->ship_class().name : "Unknown";
}

int text_width(const char* text, int font_size) {
    return MeasureText(text, font_size);
}

} // namespace

void combat_broadcast::draw(int window_width, int,
                            const combat_feed& feed) const {
    const ship* player = feed.player();
    if (!player) {
        return;
    }

    const ui_metrics& m = ui_metrics_current();
    const int font_size = ui_scaled(kFontSize, m.hud_scale, 9);
    const int line_height = ui_scaled(kLineHeight, m.hud_scale, 12);
    const int top = ui_scaled(kTop, m.hud_scale, 12);
    const std::vector<combat_line>& lines = feed.lines();
    const size_t max_lines = static_cast<size_t>(m.broadcast_max_lines);
    const size_t first = lines.size() > max_lines ? lines.size() - max_lines : 0;

    int y = top;
    for (size_t i = first; i < lines.size(); i++) {
        const combat_line& line = lines[i];
        const bool attacker_is_player =
            line.attacker == player || line.attacker_player_owned;
        const bool victim_is_player =
            line.victim == player || line.victim_player_owned;
        const bool incoming = victim_is_player && !attacker_is_player;
        const char* attacker_name = line.attacker
            ? ship_name(line.attacker)
            : (line.attacker_label ? line.attacker_label : "Unknown");
        const char* victim_name = line.victim
            ? ship_name(line.victim)
            : (line.victim_label ? line.victim_label : "Unknown");
        const char* subject = line.weapon
            ? line.weapon->name
            : (line.attacker_label ? line.attacker_label : "Weapon");

        char text[256];
        if (incoming) {
            if (line.victim == player) {
                snprintf(text, sizeof(text),
                         "%s's %s %s you, doing %.1f damage.",
                         attacker_name, subject,
                         hit_quality_verb(line.quality), line.damage);
            } else {
                snprintf(text, sizeof(text),
                         "%s's %s %s your %s, doing %.1f damage.",
                         attacker_name, subject,
                         hit_quality_verb(line.quality), victim_name,
                         line.damage);
            }
        } else {
            snprintf(text, sizeof(text), "Your %s %s %s, doing %.1f damage.",
                     subject, hit_quality_verb(line.quality),
                     victim_name, line.damage);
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

        const int x = (window_width - text_width(text, font_size)) / 2;
        DrawText(text, x + 1, y + 1, font_size, shadow);
        DrawText(text, x, y, font_size, color);

        y += line_height;
    }
}
