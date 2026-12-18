#include "combat/combat_feed.hpp"

#include <raylib.h>

#include <algorithm>

namespace {

constexpr float kMergeWindow = 0.6f;
constexpr float kMergeMaxAge = 2.0f;
constexpr int kMaxLines = 6;

int quality_rank(hit_quality quality) {
    switch (quality) {
    case hit_quality::lightly: return 0;
    case hit_quality::normal: return 1;
    case hit_quality::heavily: return 2;
    case hit_quality::smashes: return 3;
    case hit_quality::wrecks: return 4;
    }
    return 0;
}

} // namespace

const char* hit_quality_verb(hit_quality quality) {
    switch (quality) {
    case hit_quality::lightly: return "lightly hits";
    case hit_quality::normal: return "hits";
    case hit_quality::heavily: return "heavily hits";
    case hit_quality::smashes: return "smashes";
    case hit_quality::wrecks: return "wrecks";
    }
    return "hits";
}

combat_damage_roll roll_combat_damage(float base_damage) {
    hit_quality quality = hit_quality::normal;
    float multiplier = 0.0f;

    if (GetRandomValue(0, 999) < 10) {
        multiplier = 3.0f;
        quality = hit_quality::wrecks;
    } else {
        multiplier = 0.5f + static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f;
        if (multiplier < 0.7f) {
            quality = hit_quality::lightly;
        } else if (multiplier < 1.0f) {
            quality = hit_quality::normal;
        } else if (multiplier < 1.3f) {
            quality = hit_quality::heavily;
        } else {
            quality = hit_quality::smashes;
        }
    }

    return { base_damage * multiplier, quality };
}

combat_feed& combat_feed::singleton() {
    static combat_feed feed;
    return feed;
}

void combat_feed::clear() {
    lines_.clear();
}

void combat_feed::report(const combat_hit& hit) {
    if (!player_ || !hit.attacker || !hit.victim || hit.damage <= 0.0f) {
        return;
    }
    if (hit.attacker != player_ && hit.victim != player_) {
        return;
    }

    for (size_t i = 0; i < lines_.size(); i++) {
        combat_line& line = lines_[i];
        if (line.attacker != hit.attacker || line.victim != hit.victim
            || line.weapon != hit.weapon) {
            continue;
        }
        if (line.idle > kMergeWindow || line.age > kMergeMaxAge) {
            continue;
        }

        line.damage += hit.damage;
        line.count += 1;
        line.idle = 0.0f;
        if (quality_rank(hit.quality) > quality_rank(line.quality)) {
            line.quality = hit.quality;
        }

        if (i + 1 != lines_.size()) {
            combat_line moved = line;
            lines_.erase(lines_.begin() + static_cast<long>(i));
            lines_.push_back(moved);
        }
        return;
    }

    combat_line line;
    line.attacker = hit.attacker;
    line.victim = hit.victim;
    line.weapon = hit.weapon;
    line.damage = hit.damage;
    line.count = 1;
    line.quality = hit.quality;
    lines_.push_back(line);

    if (static_cast<int>(lines_.size()) > kMaxLines) {
        lines_.erase(lines_.begin());
    }
}

void combat_feed::update(float dt) {
    for (combat_line& line : lines_) {
        line.age += dt;
        line.idle += dt;
    }

    lines_.erase(
        std::remove_if(lines_.begin(), lines_.end(),
                       [](const combat_line& line) {
                           return line.age >= kLineLifetime;
                       }),
        lines_.end());
}
