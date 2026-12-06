#include "scenes/grid_scene.hpp"

#include <raylib.h>

#include "object/asteroid_field.hpp"
#include "object/black_hole.hpp"
#include "object/gate_object.hpp"
#include "object/planet.hpp"
#include "object/star.hpp"
#include "object/station_object.hpp"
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

grid_scene::grid_scene(lighting_system& lights, const grid_def& def)
    : game_scene(lights)
    , def_(&def) {}

void grid_scene::build(mesh_renderer& renderer) {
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
            objects_.add<planet>(
                spec.position, spec.sun_direction, spec.radius, look);
            break;
        }
        case grid_object_kind::station:
            objects_.add<station_object>(renderer, spec.position, spec.yaw_deg);
            break;
        case grid_object_kind::gate:
            objects_.add<gate_object>(renderer, spec.position, spec.yaw_deg);
            break;
        case grid_object_kind::asteroid_field:
            objects_.add<asteroid_field>(renderer, spec.seed);
            break;
        case grid_object_kind::black_hole: {
            auto& body = objects_.add<black_hole>(spec.position);
            hole_ = &body;
            break;
        }
        }
    }

    for (const grid_anchor_spec& anchor : def_->anchors) {
        add_anchor(anchor.position, anchor.label, anchor.destination);
    }
    for (const map_marker& marker : def_->markers) {
        map_static_.push_back(marker);
    }

    auto& player = objects_.add<ship>(
        renderer, ship_class_of(def_->ship_class), def_->spawn,
        def_->spawn_yaw_deg);
    player_ = &player;
    install_weapons(player, def_->player_weapons);

    for (const grid_enemy_spec& spec : def_->enemies) {
        ship* hostile = nullptr;
        if (spec.warp_in) {
            hostile = &objects_.add<warp_in_ship>(
                renderer, ship_class_of(spec.ship_class), spec.warp_in_start,
                spec.warp_in_end, spec.warp_in_yaw_deg);
        } else {
            hostile = &objects_.add<ship>(
                renderer, ship_class_of(spec.ship_class), spec.position,
                spec.yaw_deg);
        }
        install_weapons(*hostile, spec.weapons);
        if (spec.aim_at_player) {
            hostile->aim_at(player);
        }
        hostiles_.push_back(hostile);
    }

    if (def_->aim_at_first_enemy && !hostiles_.empty()) {
        player.aim_at(*hostiles_.front());
    }
}
