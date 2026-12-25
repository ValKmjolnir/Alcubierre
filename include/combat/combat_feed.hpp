#pragma once

#include <vector>

class ship;
struct weapon_def;

enum class hit_quality {
    lightly,
    normal,
    heavily,
    smashes,
    wrecks,
};

const char* hit_quality_verb(hit_quality quality);

struct combat_damage_roll {
    float damage = 0.0f;
    hit_quality quality = hit_quality::normal;
};

// Damage roll: 0.5x-1.5x for most shots, with a 1% chance of a 3x
// wrecking blow. The returned damage already includes the multiplier.
combat_damage_roll roll_combat_damage(float base_damage);

struct combat_hit {
    const ship* attacker = nullptr;
    const ship* victim = nullptr;
    const weapon_def* weapon = nullptr;
    float damage = 0.0f;
    hit_quality quality = hit_quality::normal;

    const void* attacker_entity = nullptr;
    const void* victim_entity = nullptr;
    const char* attacker_label = nullptr;
    const char* victim_label = nullptr;
    bool attacker_player_owned = false;
    bool victim_player_owned = false;
};

struct combat_line {
    const ship* attacker = nullptr;
    const ship* victim = nullptr;
    const weapon_def* weapon = nullptr;
    float damage = 0.0f;
    int count = 0;
    hit_quality quality = hit_quality::normal;
    float age = 0.0f;
    float idle = 0.0f;

    const void* attacker_entity = nullptr;
    const void* victim_entity = nullptr;
    const char* attacker_label = nullptr;
    const char* victim_label = nullptr;
    bool attacker_player_owned = false;
    bool victim_player_owned = false;
};

// Damage events involving the player, newest last. Repeated hits from the
// same attacker and weapon are merged so high-rate mounts do not flood the
// feed. NPC-versus-NPC hits are discarded before they reach the list.
class combat_feed {
public:
    static constexpr float kLineLifetime = 3.0f;
    static constexpr float kFadeSeconds = 0.7f;

    static combat_feed& singleton();

    void set_player(const ship* player) { player_ = player; }
    const ship* player() const { return player_; }

    void clear();
    void report(const combat_hit& hit);
    void update(float dt);

    const std::vector<combat_line>& lines() const { return lines_; }

private:
    const ship* player_ = nullptr;
    std::vector<combat_line> lines_;
};
