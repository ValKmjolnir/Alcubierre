#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "test_check.hpp"

#include "combat/weapon_def.hpp"
#include "exploration/anomaly.hpp"
#include "exploration/scan.hpp"
#include "scenes/grid_def.hpp"
#include "scenes/scene_id.hpp"
#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship_class.hpp"

namespace {

const scene_id kKeplerSites[] = {
    scene_id::fleet,
    scene_id::station,
    scene_id::gate,
    scene_id::belt,
    scene_id::kepler_relic,
    scene_id::kepler_patrol
};

const scene_id kCygnusSites[] = {
    scene_id::cygnus_gate,
    scene_id::cygnus_relay,
    scene_id::cygnus_shoal,
    scene_id::cygnus_periapsis,
    scene_id::cygnus_picket,
    scene_id::cygnus_data,
    scene_id::cygnus_combat,
    scene_id::cygnus_cache
};

const scene_id kMapSites[] = {
    scene_id::fleet,
    scene_id::station,
    scene_id::gate,
    scene_id::belt,
    scene_id::cygnus_gate,
    scene_id::cygnus_relay,
    scene_id::cygnus_shoal,
    scene_id::cygnus_periapsis,
    scene_id::cygnus_picket
};

bool is_map_site(scene_id id) {
    for (scene_id site : kMapSites) {
        if (site == id) {
            return true;
        }
    }
    return false;
}

bool has_anchor(scene_id from, scene_id to) {
    const grid_def& def = grid_def_for(from);
    for (const grid_anchor_spec& anchor : def.anchors) {
        if (anchor.destination == to) {
            return true;
        }
    }
    return false;
}

void test_site_distances() {
    const scene_id* groups[] = { kKeplerSites, kCygnusSites };
    const int group_sizes[] = { 6, 8 };

    bool self_zero = true;
    bool symmetric = true;
    bool positive_and_explicit = true;
    bool triangle = true;

    for (int g = 0; g < 2; g++) {
        const scene_id* sites = groups[g];
        const int count = group_sizes[g];
        for (int i = 0; i < count; i++) {
            self_zero = self_zero
                && site_distance_au(sites[i], sites[i]) == 0.0f;
            for (int j = 0; j < count; j++) {
                if (i == j) {
                    continue;
                }
                const float forward = site_distance_au(sites[i], sites[j]);
                const float reverse = site_distance_au(sites[j], sites[i]);
                symmetric = symmetric
                    && std::fabs(forward - reverse) < 1e-5f;
                positive_and_explicit = positive_and_explicit
                    && forward > 0.0f
                    && std::fabs(forward - 10.0f) > 1e-4f;
                for (int k = 0; k < count; k++) {
                    if (k == i || k == j) {
                        continue;
                    }
                    triangle = triangle
                        && forward <= site_distance_au(sites[i], sites[k])
                            + site_distance_au(sites[k], sites[j]) + 1e-4f;
                }
            }
        }
    }

    check(self_zero, "site distances are zero to themselves");
    check(symmetric, "site distances are symmetric");
    check(positive_and_explicit,
          "same-system site pairs avoid the 10 AU missing-pair fallback");
    check_near(site_distance_au(scene_id::fleet, scene_id::cygnus_gate),
               10.0f, 1e-4f,
               "cross-system site distance uses the 10 AU fallback");
    check(triangle, "same-system site distances satisfy the triangle inequality");
}

void test_site_geometry() {
    const scene_id* groups[] = { kKeplerSites, kCygnusSites };
    const int group_sizes[] = { 6, 8 };

    bool unit_directions = true;
    bool directions_oppose = true;
    bool anchor_lengths = true;
    bool map_lengths = true;

    for (int g = 0; g < 2; g++) {
        const scene_id* sites = groups[g];
        const int count = group_sizes[g];
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                if (i == j) {
                    continue;
                }
                const scene_id a = sites[i];
                const scene_id b = sites[j];
                const Vector3 ab = site_direction(a, b);
                const Vector3 ba = site_direction(b, a);
                unit_directions = unit_directions
                    && std::fabs(Vector3Length(ab) - 1.0f) < 1e-4f;
                directions_oppose = directions_oppose
                    && Vector3Length(Vector3Add(ab, ba)) < 1e-4f;

                const float expected = site_distance_au(a, b) * kWarpUnitsPerAu;
                const float actual = Vector3Length(site_anchor_position(a, b));
                anchor_lengths = anchor_lengths
                    && std::fabs(actual - expected) <= expected * 1e-4f + 1e-3f;

                const float map_length = Vector3Length(site_map_position(a, b));
                map_lengths = map_lengths
                    && std::fabs(map_length - kWarpCorridorDistance)
                        <= kWarpCorridorDistance * 1e-4f;
            }
        }
    }

    check(unit_directions, "site directions are unit vectors");
    check(directions_oppose, "site directions reverse between a pair");
    check(anchor_lengths, "anchor distances use the AU table and unit scale");
    check(map_lengths, "map markers keep the compressed compass distance");

    bool star_directions = true;
    for (scene_id site : kKeplerSites) {
        star_directions = star_directions
            && std::fabs(Vector3Length(site_star_direction(site)) - 1.0f)
                < 1e-4f;
    }
    check(star_directions, "Kepler sites see the star from a unit direction");

    bool hole_directions = true;
    for (scene_id site : kCygnusSites) {
        hole_directions = hole_directions
            && std::fabs(Vector3Length(site_black_hole_direction(site)) - 1.0f)
                < 1e-4f;
    }
    check(hole_directions, "Cygnus sites see the black hole from a unit direction");

    bool labels = true;
    for (scene_id site : kMapSites) {
        const char* label = site_label(site);
        labels = labels && label != nullptr && label[0] != '\0';
    }
    check(labels, "every map site has a non-empty label");
}

void test_ship_class_catalog() {
    const ship_class_def* catalog = ship_class_catalog();
    const int count = ship_class_catalog_size();

    bool ids_valid = true;
    bool durability_positive = true;
    bool movement_positive = true;
    bool models_valid = true;
    bool hardpoints_valid = true;
    bool drone_capacity_valid = true;
    bool has_drone_hull = false;

    for (int i = 0; i < count; i++) {
        const ship_class_def& cls = catalog[i];
        drone_capacity_valid = drone_capacity_valid
            && cls.drone_bay >= 0.0f && cls.drone_bandwidth >= 0.0f
            && ((cls.drone_bay > 0.0f) == (cls.drone_bandwidth > 0.0f));
        if (cls.drone_bay > 0.0f) {
            has_drone_hull = true;
        }
        ids_valid = ids_valid
            && cls.id != nullptr && cls.id[0] != '\0'
            && cls.name != nullptr && cls.name[0] != '\0'
            && cls.length > 0.0f;
        durability_positive = durability_positive
            && cls.durability.shield > 0.0f
            && cls.durability.armor > 0.0f
            && cls.durability.structure > 0.0f;
        movement_positive = movement_positive
            && cls.capacitor > 0.0f
            && cls.capacitor_recharge > 0.0f
            && cls.max_speed > 0.0f
            && cls.acceleration > 0.0f
            && cls.turn_rate_deg > 0.0f;
        if (cls.visual == hull_visual::glb) {
            models_valid = models_valid
                && cls.model_path != nullptr && cls.model_path[0] != '\0'
                && cls.model_target_length > 0.0f;
        }
        for (const hardpoint_def& hardpoint : cls.hardpoints) {
            hardpoints_valid = hardpoints_valid
                && Vector3Length(hardpoint.forward) > 0.1f
                && Vector3Length(hardpoint.up) > 0.1f
                && weapon_size_rank(hardpoint.size) >= 0
                && hardpoint.yaw_arc_deg > 0.0f
                && hardpoint.yaw_arc_deg <= 360.0f
                && hardpoint.pitch_min_deg < hardpoint.pitch_max_deg;
        }
    }

    check(count > 0 && ids_valid,
          "ship class catalog entries carry valid ids and lengths");
    check(durability_positive,
          "ship class catalog entries have positive durability");
    check(movement_positive,
          "ship class catalog entries have positive movement and capacitor");
    check(models_valid,
          "glb ship classes carry a model path and target length");
    check(hardpoints_valid,
          "ship class hardpoints declare valid axes, sizes and arcs");
    check(drone_capacity_valid && has_drone_hull,
          "ship classes pair drone bay capacity with control bandwidth");
    check(!ship_size_is_capital(ship_size::battleship)
              && ship_size_is_capital(ship_size::carrier)
              && ship_size_is_capital(ship_size::titan),
          "carrier and above use the exterior capital berth");
}

void test_grid_definitions() {
    bool ids_match = true;
    bool text_fields = true;
    bool ship_classes = true;
    bool loadouts = true;
    bool loadouts_fit = true;
    bool anchors_valid = true;
    bool anchors_reciprocal = true;
    bool objects_valid = true;
    bool ship_specs_valid = true;
    bool ship_specs_fit = true;
    bool warp_in_valid = true;
    int warp_in_count = 0;

    for (scene_id id : kMapSites) {
        const grid_def& def = grid_def_for(id);
        ids_match = ids_match && def.id == id;
        text_fields = text_fields
            && def.site != nullptr && def.site[0] != '\0'
            && def.region != nullptr && def.region[0] != '\0'
            && def.system != nullptr && def.system[0] != '\0';
        const ship_class_def* player_class =
            find_ship_class(def.ship_class);
        ship_classes = ship_classes && player_class != nullptr;

        for (size_t i = 0; i < def.player_weapons.size(); i++) {
            const weapon_def* weapon =
                find_weapon(def.player_weapons[i]);
            loadouts = loadouts && weapon != nullptr;
            if (weapon) {
                loadouts_fit = loadouts_fit
                    && player_class != nullptr
                    && i < player_class->hardpoints.size()
                    && weapon_fits(
                        player_class->hardpoints[i].size, weapon->size);
            }
        }

        for (const grid_anchor_spec& anchor : def.anchors) {
            anchors_valid = anchors_valid
                && anchor.destination != id
                && is_map_site(anchor.destination)
                && anchor.label != nullptr && anchor.label[0] != '\0';
            anchors_reciprocal = anchors_reciprocal
                && has_anchor(anchor.destination, id);
        }

        for (const grid_object_spec& object : def.objects) {
            switch (object.kind) {
            case grid_object_kind::planet:
                objects_valid = objects_valid
                    && object.texture != nullptr && object.texture[0] != '\0'
                    && object.radius > 0.0f;
                break;
            case grid_object_kind::station:
            case grid_object_kind::gate:
            case grid_object_kind::container:
                objects_valid = objects_valid
                    && object.model != nullptr && object.model[0] != '\0'
                    && object.model_length > 0.0f;
                break;
            case grid_object_kind::star:
            case grid_object_kind::asteroid_field:
            case grid_object_kind::black_hole:
                break;
            }
        }

        for (const grid_ship_spec& unit : def.ships) {
            const ship_class_def* unit_class =
                find_ship_class(unit.ship_class);
            ship_specs_valid = ship_specs_valid && unit_class != nullptr;
            for (size_t i = 0; i < unit.weapons.size(); i++) {
                const weapon_def* weapon = find_weapon(unit.weapons[i]);
                ship_specs_valid = ship_specs_valid && weapon != nullptr;
                if (weapon) {
                    ship_specs_fit = ship_specs_fit
                        && unit_class != nullptr
                        && i < unit_class->hardpoints.size()
                        && weapon_fits(
                            unit_class->hardpoints[i].size, weapon->size);
                }
            }
            if (unit.warp_in) {
                warp_in_count++;
                const Vector3 travel = Vector3Subtract(
                    unit.warp_in_end, unit.warp_in_start);
                const Vector3 horizontal = Vector3Normalize(
                    Vector3 { travel.x, 0.0f, travel.z });
                const Vector3 forward = Vector3Transform(
                    Vector3 { 0.0f, 0.0f, -1.0f },
                    MatrixRotateY(unit.warp_in_yaw_deg * DEG2RAD));
                warp_in_valid = warp_in_valid
                    && Vector3Length(travel) > 1.0f
                    && Vector3Distance(unit.warp_in_end, def.spawn) > 1.0f
                    && Vector3Distance(unit.warp_in_start, def.spawn) > 1.0f
                    && Vector3DotProduct(horizontal, forward) > 0.99f;
            }
        }
    }

    check(ids_match, "grid definitions are looked up by their own scene id");
    check(text_fields, "grid definitions name their site, region and system");
    check(ship_classes, "grid player and NPC classes exist in the catalog");
    check(loadouts, "grid player and NPC weapons exist in the catalog");
    check(loadouts_fit,
          "grid player weapons fit their hardpoint slots in order");
    check(anchors_valid,
          "grid anchors point at another map site with a label");
    check(anchors_reciprocal, "every grid anchor has a matching return anchor");
    check(objects_valid,
          "grid planets, stations and gates carry their required assets");
    check(ship_specs_valid,
          "grid ship specs reference catalog classes and weapons");
    check(ship_specs_fit,
          "grid NPC weapons fit their hardpoint slots in order");
    check(warp_in_count > 0 && warp_in_valid,
          "warp-in specs arrive from afar along their yaw");
}

}

void test_exploration_sites() {
    const signal_def* defs = signal_definitions();
    const int count = signal_definition_count();
    bool defs_ok = true;
    bool anchors_ok = true;
    bool containers_ok = true;
    bool combat_ok = true;

    for (int i = 0; i < count; i++) {
        const signal_def& signal = defs[i];
        const grid_def& def = grid_def_for(signal.site);
        defs_ok = defs_ok
            && def.id == signal.site
            && TextIsEqual(def.system, signal.system)
            && def.markers.empty();
        anchors_ok = anchors_ok && !def.anchors.empty();
        for (const grid_anchor_spec& anchor : def.anchors) {
            anchors_ok = anchors_ok
                && anchor.destination != def.id
                && is_map_site(anchor.destination)
                && anchor.label != nullptr && anchor.label[0] != '\0'
                && TextIsEqual(
                    grid_def_for(anchor.destination).system, def.system)
                && !has_anchor(anchor.destination, def.id);
        }
        int container_count = 0;
        int hostile_count = 0;
        for (const grid_object_spec& object : def.objects) {
            if (object.kind != grid_object_kind::container) {
                continue;
            }
            container_count++;
            containers_ok = containers_ok
                && object.model != nullptr && object.model[0] != '\0'
                && object.model_length > 0.0f
                && object.container_seed != 0
                && object.data_container
                    == (signal.kind == signal_kind::data);
        }
        for (const grid_ship_spec& unit : def.ships) {
            if (unit.relation != ship_relation::hostile) {
                continue;
            }
            hostile_count++;
            const ship_class_def* cls = find_ship_class(unit.ship_class);
            combat_ok = combat_ok && cls != nullptr && unit.auto_engage;
            for (size_t w = 0; w < unit.weapons.size(); w++) {
                const weapon_def* weapon = find_weapon(unit.weapons[w]);
                combat_ok = combat_ok && weapon != nullptr
                    && cls != nullptr && w < cls->hardpoints.size()
                    && weapon_fits(cls->hardpoints[w].size, weapon->size);
            }
        }
        if (signal.kind == signal_kind::relic
            || signal.kind == signal_kind::data) {
            containers_ok = containers_ok
                && container_count > 0 && hostile_count == 0;
        } else {
            combat_ok = combat_ok
                && hostile_count > 0 && container_count == 0;
        }
    }

    check(defs_ok,
          "exploration sites match their signal system and carry no map markers");
    check(anchors_ok,
          "exploration sites anchor back to their system's map sites only");
    check(containers_ok,
          "relic and data sites place lootable cache containers");
    check(combat_ok,
          "combat sites spawn auto-engaging hostile guards");
}

void test_anomaly_sites() {
    const anomaly_def* defs = anomaly_definitions();
    const int count = anomaly_definition_count();
    bool defs_ok = true;
    bool anchors_ok = true;
    bool content_ok = true;

    for (int i = 0; i < count; i++) {
        const anomaly_def& anomaly = defs[i];
        const grid_def& def = grid_def_for(anomaly.site);
        defs_ok = defs_ok
            && def.id == anomaly.site
            && TextIsEqual(def.system, anomaly.system)
            && def.markers.empty();
        anchors_ok = anchors_ok && !def.anchors.empty();
        for (const grid_anchor_spec& anchor : def.anchors) {
            anchors_ok = anchors_ok
                && anchor.destination != def.id
                && is_map_site(anchor.destination)
                && anchor.label != nullptr && anchor.label[0] != '\0'
                && TextIsEqual(
                    grid_def_for(anchor.destination).system, def.system)
                && !has_anchor(anchor.destination, def.id);
        }
        int container_count = 0;
        int hostile_count = 0;
        for (const grid_object_spec& object : def.objects) {
            if (object.kind == grid_object_kind::container) {
                container_count++;
            }
        }
        for (const grid_ship_spec& unit : def.ships) {
            if (unit.relation == ship_relation::hostile) {
                hostile_count++;
            }
        }
        if (anomaly.kind == signal_kind::combat) {
            content_ok = content_ok && hostile_count > 0
                && container_count == 0;
        } else {
            content_ok = content_ok && container_count > 0
                && hostile_count == 0;
        }
    }

    check(defs_ok,
          "anomaly sites match their system and carry no map markers");
    check(anchors_ok,
          "anomaly sites anchor back to their system's map sites only");
    check(content_ok,
          "anomaly sites hold the caches or guards their kind calls for");
}

void run_scene_tests() {
    test_site_distances();
    test_site_geometry();
    test_ship_class_catalog();
    test_grid_definitions();
    test_exploration_sites();
    test_anomaly_sites();
}
