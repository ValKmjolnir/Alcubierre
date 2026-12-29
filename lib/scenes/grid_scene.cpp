#include "scenes/grid_scene.hpp"

#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ai/ship_ai.hpp"
#include "combat/loot.hpp"
#include "combat/weapon_mount.hpp"
#include "object/asteroid_field.hpp"
#include "object/black_hole.hpp"
#include "object/drone.hpp"
#include "object/gate_object.hpp"
#include "object/planet.hpp"
#include "object/relic_container.hpp"
#include "object/star.hpp"
#include "object/station_object.hpp"
#include "object/wreck.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ship/warp_in_ship.hpp"

namespace {

const ship_class_def& ship_class_of(const char* id) {
    const ship_class_def* def = find_ship_class(id);
    if (!def) {
        TraceLog(LOG_FATAL, "unknown ship class %s", id);
    }
    return *def;
}

void install_weapons(ship& target, const std::vector<const char*>& weapons) {
    for (size_t i = 0; i < weapons.size(); i++) {
        const weapon_def* weapon = find_weapon(weapons[i]);
        if (!weapon) {
            TraceLog(LOG_ERROR, "unknown weapon %s", weapons[i]);
            continue;
        }
        target.install_weapon(static_cast<int>(i), *weapon);
    }
}

}

grid_scene::grid_scene(lighting_system& lights, const grid_def& def,
                       const player_ship_state* player_state,
                       site_state_store* site_states)
    : game_scene(lights)
    , def_(&def)
    , has_player_state_(player_state != nullptr)
    , player_state_(player_state ? *player_state : player_ship_state {})
    , site_states_(site_states) {}

void grid_scene::build(mesh_renderer& renderer) {
    renderer_ = &renderer;
    const site_state* saved_site =
        site_states_ ? site_states_->find(def_->id) : nullptr;
    for (const grid_object_spec& spec : def_->objects) {
        switch (spec.kind) {
        case grid_object_kind::star: {
            auto& body = objects_.add<star>(
                spec.position, spec.light_color.r, spec.light_color.g,
                spec.light_color.b, spec.light_color.a);
            body.set_intensity(spec.intensity);
            body.set_scale(spec.scale);
            star_ = &body;
            break;
        }
        case grid_object_kind::planet: {
            planet_style look;
            look.texture = spec.texture;
            look.albedo = WHITE;
            look.atmosphere = spec.atmosphere;
            look.sun_color = spec.sun_color;
            look.day_seconds = spec.day_seconds;
            look.axial_tilt_degrees = spec.axial_tilt_degrees;
            look.ring_inner_radius = spec.ring_inner_radius;
            look.ring_outer_radius = spec.ring_outer_radius;
            look.ring_color = spec.ring_color;
            objects_.add<planet>(
                spec.position, spec.sun_direction, spec.radius, look);
            break;
        }
        case grid_object_kind::station: {
            auto& station = objects_.add<station_object>(
                renderer, spec.position, spec.yaw_deg, spec.model,
                spec.model_length);
            stations_.push_back(&station);
            break;
        }
        case grid_object_kind::gate:
            objects_.add<gate_object>(
                renderer, spec.position, spec.yaw_deg, spec.model,
                spec.model_length);
            break;
        case grid_object_kind::asteroid_field: {
            asteroid_field_config config;
            config.rock_count = spec.field_rock_count;
            config.large_rock_count = spec.field_large_rock_count;
            config.inner_radius = spec.field_inner_radius;
            config.outer_radius = spec.field_outer_radius;
            config.height_range = spec.field_height_range;
            config.fragment_fraction = spec.field_fragment_fraction;
            config.fragment_size_min = spec.field_fragment_size_min;
            config.fragment_size_max = spec.field_fragment_size_max;
            config.rock_size_min = spec.field_rock_size_min;
            config.rock_size_max = spec.field_rock_size_max;
            config.large_radius_min = spec.field_large_radius_min;
            config.large_radius_max = spec.field_large_radius_max;
            config.large_height_range = spec.field_large_height_range;
            config.large_size_min = spec.field_large_size_min;
            config.large_size_max = spec.field_large_size_max;
            auto& field = objects_.add<asteroid_field>(
                renderer, spec.seed, config);
            const size_t field_index = fields_.size();
            fields_.push_back(&field);
            if (site_states_) {
                if (const site_state* saved =
                        site_states_->find(def_->id)) {
                    if (field_index < saved->asteroid_fields.size()) {
                        field.restore_state(
                            saved->asteroid_fields[field_index]);
                    }
                }
            }
            for (asteroid_rock* rock : field.mineable_rocks()) {
                asteroids_.push_back(rock);
            }
            break;
        }
        case grid_object_kind::black_hole: {
            auto& body = objects_.add<black_hole>(spec.position);
            hole_ = &body;
            break;
        }
        case grid_object_kind::container: {
            const bool data = spec.data_container;
            const char* default_model = data
                ? "assets/models/kenney_space_kit/craft_cargoB.glb"
                : "assets/models/kenney_space_kit/craft_cargoA.glb";
            const char* model_path =
                (spec.model && spec.model[0] != '\0')
                ? spec.model
                : default_model;
            const float length =
                spec.model_length > 0.0f ? spec.model_length : 18.0f;
            const Color tint = data
                ? Color { 150, 220, 255, 255 }
                : Color { 255, 210, 150, 255 };
            const size_t container_index = containers_.size();
            auto& cache = objects_.add<relic_container>(
                renderer, model_path, length, spec.position, spec.yaw_deg,
                data ? "DATA CACHE" : "RELIC CACHE",
                roll_container_loot(data, spec.container_seed), tint);
            if (saved_site
                && container_index < saved_site->containers_looted.size()
                && saved_site->containers_looted[container_index]) {
                cache.mark_looted();
            }
            containers_.push_back(&cache);
            break;
        }
        }
    }

    for (const grid_anchor_spec& anchor : def_->anchors) {
        add_anchor(anchor.position, anchor.label, anchor.destination,
                   anchor.display_distance_ly);
    }
    for (const map_marker& marker : def_->markers) {
        map_static_.push_back(marker);
    }

    const char* player_class = has_player_state_
        ? player_state_.class_id.c_str()
        : def_->ship_class;
    auto& player = objects_.add<ship>(
        renderer, ship_class_of(player_class), def_->spawn,
        def_->spawn_yaw_deg);
    player_ = &player;
    player.set_relation(ship_relation::friendly);
    if (has_player_state_) {
        player.apply_loadout(player_state_.weapons);
        if (player_state_.has_runtime) {
            player.restore_runtime_state(player_state_.runtime);
        }
    } else {
        install_weapons(player, def_->player_weapons);
    }

    if (saved_site) {
        for (const wreck_state& ws : saved_site->wrecks) {
            const ship_class_def* wcls =
                find_ship_class(ws.class_id.c_str());
            if (!wcls) {
                continue;
            }
            add_wreck(*wcls, ws.position, ws.yaw_deg, ws.cargo, ws.salvage);
        }
    }
    size_t ship_index = 0;
    for (const grid_ship_spec& spec : def_->ships) {
        const ship_runtime_state* saved_runtime =
            saved_site && ship_index < saved_site->ships.size()
            ? &saved_site->ships[ship_index]
            : nullptr;
        add_ship_unit(spec, saved_runtime, true);
        ship_index++;
    }

    for (ship* unit : engaged_) {
        if (!unit || unit->destroyed() || unit->warping()
            || unit->current_target() != nullptr) {
            continue;
        }
        if (targetable* next = nearest_opponent(*unit)) {
            unit->aim_at(*next);
        }
    }
}

ship* grid_scene::add_ship_unit(const grid_ship_spec& spec,
                                const ship_runtime_state* saved_state,
                                bool restore_aim) {
    if (!renderer_) {
        return nullptr;
    }
    ship* unit = nullptr;
    if (spec.warp_in) {
        unit = &objects_.add<warp_in_ship>(
            *renderer_, ship_class_of(spec.ship_class), spec.warp_in_start,
            spec.warp_in_end, spec.warp_in_yaw_deg);
    } else {
        unit = &objects_.add<ship>(
            *renderer_, ship_class_of(spec.ship_class), spec.position,
            spec.yaw_deg);
    }
    unit->set_relation(spec.relation);
    unit->set_faction(spec.faction);
    install_weapons(*unit, spec.weapons);
    if (saved_state) {
        unit->restore_runtime_state(*saved_state);
    }
    if (unit->destroyed()) {
        wreck_spawned_.push_back(unit);
    }
    if (restore_aim && spec.aim_at_player
        && spec.relation == ship_relation::hostile
        && player_ && !unit->destroyed()) {
        unit->aim_at(*player_);
    }

    ships_.push_back(unit);
    site_ships_.push_back(unit);
    ship_ai_runtime ai;
    ai.profile = ship_ai_profile_for(spec.ai_behavior);
    ai.active = unit->relation() != ship_relation::neutral;
    ship_ai_.push_back(ai);
    ship_respawn_timers_.push_back(0.0f);
    if (unit->relation() == ship_relation::hostile) {
        hostiles_.push_back(unit);
    } else if (unit->relation() == ship_relation::friendly) {
        friendlies_.push_back(unit);
    }
    if (spec.auto_engage && !unit->destroyed()) {
        engaged_.push_back(unit);
    }
    return unit;
}

ship* grid_scene::spawn_ship(const grid_ship_spec& spec) {
    return add_ship_unit(spec, nullptr, true);
}

bool grid_scene::hits_station(const Ray& ray) const {
    const Vector3 end = Vector3Add(
        ray.position, Vector3Scale(ray.direction, 20000.0f));
    for (const station_object* station : stations_) {
        if (station && station->hits_mesh(ray.position, end)) {
            return true;
        }
    }
    return false;
}

bool grid_scene::station_dock_exit(Vector3& position, Vector3& forward) const {
    for (const station_object* station : stations_) {
        if (station && station->dock_exit_pose(position, forward)) {
            return true;
        }
    }
    return false;
}

bool grid_scene::station_capital_berth(Vector3& position,
                                        Vector3& forward) const {
    for (const station_object* station : stations_) {
        if (station && station->capital_berth_pose(position, forward)) {
            return true;
        }
    }
    return false;
}

std::string grid_scene::ai_debug_text(const ship* unit) const {
    if (!unit) {
        return {};
    }
    for (size_t i = 0; i < site_ships_.size() && i < ship_ai_.size(); i++) {
        if (site_ships_[i] != unit) {
            continue;
        }
        const ship_ai_runtime& runtime = ship_ai_[i];
        if (!runtime.active) {
            return "AI: INACTIVE";
        }
        const char* behavior = "ORBIT";
        if (runtime.profile.behavior == ship_ai_behavior::keep_range) {
            behavior = "KEEP RANGE";
        } else if (runtime.profile.behavior == ship_ai_behavior::stationary) {
            behavior = "STATIONARY";
        }
        const char* order = "IDLE";
        switch (runtime.applied_order) {
        case ship_ai_order::none: order = "IDLE"; break;
        case ship_ai_order::approach: order = "APPROACH"; break;
        case ship_ai_order::orbit: order = "ORBIT"; break;
        case ship_ai_order::keep_range: order = "KEEP RANGE"; break;
        }
        char text[128];
        snprintf(text, sizeof(text), "AI: %s  RANGE %d  ORDER %s",
                 behavior,
                 static_cast<int>(runtime.state.preferred_range + 0.5f),
                 order);
        return text;
    }
    return {};
}

bool grid_scene::site_complete() const {
    if (!containers_.empty()) {
        for (const relic_container* cache : containers_) {
            if (cache && !cache->looted()) {
                return false;
            }
        }
        return true;
    }
    if (!hostiles_.empty()) {
        for (const ship* unit : hostiles_) {
            if (unit && !unit->destroyed()) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool grid_scene::is_valid_opponent(const ship& seeker,
                                   const targetable* candidate) const {
    if (!candidate || candidate == &seeker || candidate->destroyed()) {
        return false;
    }
    if (candidate->kind() == target_kind::ship
        && static_cast<const ship*>(candidate)->warping()) {
        return false;
    }
    if (seeker.relation() == ship_relation::neutral
        || candidate->relation() == ship_relation::neutral) {
        return false;
    }
    const bool seeker_hostile = seeker.relation() == ship_relation::hostile;
    const bool candidate_hostile =
        candidate->relation() == ship_relation::hostile;
    return candidate_hostile != seeker_hostile;
}

float grid_scene::max_weapon_range(const ship& unit) const {
    float max_range = 0.0f;
    const int count = unit.hardpoint_count();
    for (int i = 0; i < count; i++) {
        const weapon_mount* mount = unit.mount_at(i);
        if (!mount || mount->def().category != weapon_category::offensive) {
            continue;
        }
        max_range = std::max(max_range, mount->def().range);
    }
    return max_range;
}

targetable* grid_scene::nearest_opponent(const ship& seeker) const {
    if (seeker.relation() == ship_relation::neutral) {
        return nullptr;
    }
    targetable* best = nullptr;
    float best_distance = 0.0f;

    auto consider = [&](targetable* candidate) {
        if (!is_valid_opponent(seeker, candidate)) {
            return;
        }
        const float distance =
            Vector3Distance(seeker.position(), candidate->aim_point());
        if (best == nullptr || distance < best_distance) {
            best = candidate;
            best_distance = distance;
        }
    };

    consider(player_);
    for (ship* unit : hostiles_) {
        consider(unit);
    }
    for (ship* unit : friendlies_) {
        consider(unit);
    }
    for (drone* unit : drones_) {
        if (unit && unit->active_combatant()) {
            consider(unit);
        }
    }
    return best;
}

void grid_scene::update(float dt) {
    game_scene::update(dt);

    for (ship* unit : site_ships_) {
        if (!unit || !unit->destroyed()) {
            continue;
        }
        if (std::find(wreck_spawned_.begin(), wreck_spawned_.end(), unit)
            != wreck_spawned_.end()) {
            continue;
        }
        wreck_spawned_.push_back(unit);
        if (ship_destroyed_callback_) {
            ship_destroyed_callback_(*unit);
        }
        const ship_class_def& cls = unit->ship_class();
        if (TextIsEqual(cls.id, "capsule")) {
            continue;
        }
        const unsigned int seed = wreck_seed_++;
        add_wreck(cls, unit->position(), unit->yaw_deg(),
                  roll_wreck_loot(cls, seed),
                  roll_wreck_salvage(cls, seed));
    }

    for (size_t i = 0; i < site_ships_.size()
         && i < def_->ships.size(); i++) {
        const grid_ship_spec& spec = def_->ships[i];
        if (spec.respawn_seconds <= 0.0f) {
            continue;
        }
        ship* unit = site_ships_[i];
        if (!unit) {
            continue;
        }
        if (!unit->destroyed()) {
            ship_respawn_timers_[i] = 0.0f;
            continue;
        }
        if (ship_respawn_timers_[i] <= 0.0f) {
            ship_respawn_timers_[i] = spec.respawn_seconds;
            continue;
        }
        ship_respawn_timers_[i] -= dt;
        if (ship_respawn_timers_[i] > 0.0f) {
            continue;
        }
        ship_respawn_timers_[i] = 0.0f;

        ship_runtime_state full;
        full.health = unit->max_health();
        full.capacitor = unit->capacitor_max();
        full.weapons.assign(
            static_cast<size_t>(unit->hardpoint_count()),
            weapon_runtime_state {});
        unit->restore_runtime_state(full);
        unit->clear_targets();
        unit->halt_navigation();
        unit->set_position(spec.position);
        unit->set_yaw_deg(spec.yaw_deg);
        if (i < ship_ai_.size()) {
            ship_ai_[i].state = {};
            ship_ai_[i].applied_order = ship_ai_order::none;
            ship_ai_[i].applied_target = nullptr;
            ship_ai_[i].applied_range = 0.0f;
        }
        if (spec.aim_at_player && player_ && !player_->destroyed()) {
            unit->aim_at(*player_);
        }
        auto wreck = std::find(
            wreck_spawned_.begin(), wreck_spawned_.end(), unit);
        if (wreck != wreck_spawned_.end()) {
            wreck_spawned_.erase(wreck);
        }
    }

    for (size_t i = 0; i < site_ships_.size(); i++) {
        ship* unit = site_ships_[i];
        if (!unit || unit->destroyed() || i >= ship_ai_.size()) {
            continue;
        }
        ship_ai_runtime& runtime = ship_ai_[i];
        if (!runtime.active) {
            continue;
        }
        if (unit->warping()) {
            if (unit->current_target() != nullptr) {
                unit->clear_targets();
            }
            if (runtime.applied_order != ship_ai_order::none) {
                unit->halt_navigation();
                runtime.applied_order = ship_ai_order::none;
                runtime.applied_range = 0.0f;
            }
            continue;
        }

        targetable* current = const_cast<targetable*>(unit->current_target());
        targetable* desired = nullptr;
        const targetable* attacker = unit->recent_attacker();
        if (attacker && is_valid_opponent(*unit, attacker)) {
            desired = const_cast<targetable*>(attacker);
        } else {
            drone* drone_attacker = nullptr;
            if (current == player_) {
                for (drone* candidate : drones_) {
                    if (candidate && candidate->active_combatant()
                        && candidate->engagement_target() == unit) {
                        drone_attacker = candidate;
                        break;
                    }
                }
            }
            if (drone_attacker) {
                desired = drone_attacker;
            } else if (current && is_valid_opponent(*unit, current)) {
                desired = current;
            } else if (std::find(engaged_.begin(), engaged_.end(), unit)
                       != engaged_.end()) {
                desired = nearest_opponent(*unit);
            }
        }

        if (!desired) {
            if (unit->current_target() != nullptr) {
                unit->clear_targets();
            }
            if (runtime.applied_order != ship_ai_order::none) {
                unit->halt_navigation();
            }
            runtime.state = {};
            runtime.applied_order = ship_ai_order::none;
            runtime.applied_target = nullptr;
            runtime.applied_range = 0.0f;
            continue;
        }

        if (unit->current_target() != desired) {
            if (unit->current_target() != nullptr) {
                unit->clear_targets();
            }
            unit->aim_at(*desired);
            runtime.state = {};
            runtime.applied_order = ship_ai_order::none;
            runtime.applied_range = 0.0f;
        }
        runtime.applied_target = desired;

        const float distance =
            Vector3Distance(unit->position(), desired->aim_point());
        const float max_range = max_weapon_range(*unit);
        const ship_ai_decision decision = ship_ai_update(
            runtime.profile, runtime.state, max_range,
            unit->ship_class().length, desired->marker_length(), true,
            distance);
        if (decision.order != runtime.applied_order
            || fabsf(decision.range - runtime.applied_range) > 0.5f) {
            switch (decision.order) {
            case ship_ai_order::approach:
                unit->order_approach(*desired);
                break;
            case ship_ai_order::orbit:
                unit->order_orbit(*desired, decision.range);
                break;
            case ship_ai_order::keep_range:
                unit->order_keep_at_range(*desired, decision.range);
                break;
            case ship_ai_order::none:
                unit->halt_navigation();
                break;
            }
            runtime.applied_order = decision.order;
            runtime.applied_range = decision.range;
        }
    }

    if (site_states_) {
        site_state& state = site_states_->for_site(def_->id);
        state.asteroid_fields.resize(fields_.size());
        for (size_t i = 0; i < fields_.size(); i++) {
            fields_[i]->export_state(state.asteroid_fields[i]);
        }
        state.ships.resize(site_ships_.size());
        for (size_t i = 0; i < site_ships_.size(); i++) {
            site_ships_[i]->write_runtime_state(state.ships[i]);
        }
        size_t live_wrecks = 0;
        for (const wreck* w : wrecks_) {
            if (!w || w->destroyed()) {
                continue;
            }
            if (live_wrecks == state.wrecks.size()) {
                state.wrecks.emplace_back();
            }
            wreck_state& saved = state.wrecks[live_wrecks++];
            saved.class_id = w->class_id();
            saved.position = w->position();
            saved.yaw_deg = w->yaw_deg();
            saved.cargo = w->cargo();
            saved.salvage = w->salvage_items();
        }
        state.wrecks.resize(live_wrecks);
        state.containers_looted.resize(containers_.size());
        for (size_t i = 0; i < containers_.size(); i++) {
            state.containers_looted[i] =
                containers_[i] && containers_[i]->looted();
        }
    }
}
