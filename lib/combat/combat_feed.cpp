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

const void* attacker_key(const combat_hit& hit) {
    return hit.attacker ? static_cast<const void*>(hit.attacker)
                        : hit.attacker_entity;
}

const void* victim_key(const combat_hit& hit) {
    return hit.victim ? static_cast<const void*>(hit.victim)
                      : hit.victim_entity;
}

const void* attacker_key(const combat_line& line) {
    return line.attacker ? static_cast<const void*>(line.attacker)
                         : line.attacker_entity;
}

const void* victim_key(const combat_line& line) {
    return line.victim ? static_cast<const void*>(line.victim)
                       : line.victim_entity;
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
    if (!player_ || hit.damage <= 0.0f) {
        return;
    }
    const bool attacker_is_player =
        hit.attacker == player_ || hit.attacker_player_owned;
    const bool victim_is_player =
        hit.victim == player_ || hit.victim_player_owned;
    if (!attacker_is_player && !victim_is_player) {
        return;
    }
    if (!attacker_key(hit) || !victim_key(hit)) {
        return;
    }

    for (size_t i = 0; i < lines_.size(); i++) {
        combat_line& line = lines_[i];
        if (attacker_key(line) != attacker_key(hit)
            || victim_key(line) != victim_key(hit)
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
    line.attacker_entity = hit.attacker_entity;
    line.victim_entity = hit.victim_entity;
    line.attacker_label = hit.attacker_label;
    line.victim_label = hit.victim_label;
    line.attacker_player_owned = attacker_is_player;
    line.victim_player_owned = victim_is_player;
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
