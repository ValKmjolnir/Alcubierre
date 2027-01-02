#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "test_check.hpp"

#include "combat/combat_feed.hpp"
#include "combat/weapon_def.hpp"
#include "combat/weapon_mount.hpp"
#include "drone/drone.hpp"
#include "lighting_system.hpp"
#include "object/asteroid_field.hpp"
#include "object/drone.hpp"
#include "object/model_object.hpp"
#include "object/wreck.hpp"
#include "rendering/mesh_renderer.hpp"
#include "reputation/reputation.hpp"
#include "scenes/grid_def.hpp"
#include "scenes/grid_scene.hpp"
#include "ship/ore_def.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ui/target_list.hpp"

namespace {

constexpr float kStep = 1.0f / 60.0f;

struct null_renderer: mesh_renderer {
    void draw_lit_mesh(const Mesh&, const Matrix&, const lit_surface&) override {}
};

void run_steps(ship& unit, int steps) {
    for (int i = 0; i < steps; i++) {
        unit.update(kStep);
    }
}

void test_damage_and_repair(const ship_class_def& cls,
                            null_renderer& renderer) {
    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const ship_durability max = unit.max_health();
        unit.take_damage(max.shield + 50.0f);
        check_near(unit.health().shield, 0.0f, 0.01f,
                   "shield absorbs damage first");
        check_near(unit.health().armor, max.armor - 50.0f, 0.01f,
                   "overflow damage spills into armor");
        check_near(unit.health().structure, max.structure, 0.01f,
                   "armor still covers the structure");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const ship_durability max = unit.max_health();
        unit.take_damage(
            max.shield + max.armor + max.structure - 100.0f);
        check_near(unit.health().structure, 100.0f, 0.01f,
                   "large damage leaves the remaining structure");
        check(!unit.destroyed(), "ship survives with positive structure");
        unit.take_damage(200.0f);
        check(unit.destroyed(), "ship is destroyed when structure reaches zero");
        check_near(unit.health().structure, 0.0f, 0.01f,
                   "structure does not go below zero");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const ship_durability max = unit.max_health();
        unit.take_damage(-50.0f);
        check_near(unit.health().shield, max.shield, 0.01f,
                   "negative damage is ignored");
        check_near(unit.health().armor, max.armor, 0.01f,
                   "negative damage leaves armor unchanged");
        check_near(unit.health().structure, max.structure, 0.01f,
                   "negative damage leaves structure unchanged");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const ship_durability max = unit.max_health();
        unit.take_damage(max.shield + max.armor + 200.0f);
        unit.repair_shield(10000.0f);
        unit.repair_armor(10000.0f);
        check_near(unit.health().shield, max.shield, 0.01f,
                   "shield repair caps at the class maximum");
        check_near(unit.health().armor, max.armor, 0.01f,
                   "armor repair caps at the class maximum");
    }
}

void test_shield_geometry(const ship_class_def& cls,
                          null_renderer& renderer) {
    ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    Vector3 half_extents {};
    const bool has_extents = unit.hull_half_extents(half_extents);
    check(has_extents, "corvette hull reports half extents");
    if (!has_extents) {
        return;
    }

    Vector3 hit {};
    check(unit.shield_impact(
              Vector3 { 0.0f, 0.0f, -100.0f },
              Vector3 { 0.0f, 0.0f, 100.0f }, hit),
          "ray through the ship hits the shield");
    check(hit.z < 0.0f && hit.z > -100.0f,
          "shield hit lands on the near face of the ellipsoid");

    Vector3 reverse_hit {};
    check(unit.shield_impact(
              Vector3 { 0.0f, 0.0f, 100.0f },
              Vector3 { 0.0f, 0.0f, -100.0f }, reverse_hit),
          "ray from the opposite side also hits the shield");
    check(reverse_hit.z > 0.0f,
          "opposite-side hit lands on that side of the ellipsoid");

    check(!unit.shield_impact(
              Vector3 { 0.0f, 0.0f, -100.0f },
              Vector3 { 0.0f, 0.0f, -200.0f }, hit),
          "ray moving away from the ship misses the shield");
    check(!unit.shield_impact(
              Vector3 { 0.0f, half_extents.y * 2.0f, -100.0f },
              Vector3 { 0.0f, half_extents.y * 2.0f, 100.0f }, hit),
          "ray passing above the shield ellipsoid misses");
    check(unit.shield_impact(
              Vector3 { 0.0f, half_extents.y * 1.2f, -100.0f },
              Vector3 { 0.0f, half_extents.y * 1.2f, 100.0f }, hit),
          "ray inside the shield padding hits the ellipsoid");

    unit.take_damage(unit.max_health().shield);
    check(!unit.shield_impact(
              Vector3 { 0.0f, 0.0f, -100.0f },
              Vector3 { 0.0f, 0.0f, 100.0f }, hit),
          "depleted shield no longer registers impacts");
}

void test_weapon_fitting_and_gating(const ship_class_def& cls,
                                    null_renderer& renderer) {
    const weapon_def* laser = find_weapon("pulse_laser_s");
    const weapon_def* capital = find_weapon("beam_lance_c");
    check(laser != nullptr, "pulse laser is in the catalog");
    check(capital != nullptr, "beam lance is in the catalog");
    if (!laser || !capital) {
        return;
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        check(!owner.install_weapon(-1, *laser),
              "weapon install rejects a negative slot");
        check(!owner.install_weapon(owner.hardpoint_count(), *laser),
              "weapon install rejects a slot past the hardpoint list");
        check(!owner.install_weapon(0, *capital),
              "capital weapon does not fit a small hardpoint");
        check(owner.mount_at(0) == nullptr,
              "failed install leaves the hardpoint empty");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
        check(owner.install_weapon(0, *laser), "pulse laser fits slot zero");
        weapon_mount* mount = owner.mount_at(0);
        check(mount != nullptr, "mounted laser is reachable");
        if (!mount) {
            return;
        }
        owner.aim_at(target);
        run_steps(owner, 30);
        check(!owner.is_locked(&target),
              "lock is still acquiring half a second in");
        check(!mount->cycling(),
              "weapon does not cycle before the lock completes");
        check_near(target.health().shield, target.max_health().shield, 0.01f,
                   "weapon deals no damage before the lock completes");
        run_steps(owner, 150);
        check(owner.is_locked(&target), "lock completes in flight");
        check(target.health().shield < target.max_health().shield,
              "weapon fires once the lock completes");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const float beyond_range = laser->range * 1.5f;
        ship target(renderer, cls, { 0.0f, 0.0f, -beyond_range }, 0.0f);
        check(owner.install_weapon(0, *laser), "laser installs for range check");
        owner.aim_at(target);
        run_steps(owner, 170);
        check(owner.is_locked(&target),
              "out-of-range target still completes the lock");
        check(!owner.mount_at(0)->cycling(),
              "weapon does not cycle when the target is out of range");
        check_near(target.health().shield, target.max_health().shield, 0.01f,
                   "out-of-range target takes no damage");
    }
}

void test_capacitor_gating(const ship_class_def& cls,
                           null_renderer& renderer) {
    const weapon_def* laser = find_weapon("pulse_laser_s");
    if (!laser) {
        return;
    }
    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
    check(owner.install_weapon(0, *laser), "laser installs for capacitor check");
    weapon_mount* mount = owner.mount_at(0);
    if (!mount) {
        return;
    }
    owner.aim_at(target);

    bool unpowered_cycle_kept = false;
    for (int i = 0; i < 170; i++) {
        owner.update(kStep);
        owner.consume_capacitor(owner.capacitor());
        if (owner.is_locked(&target) && mount->cycling()
            && target.health().shield == target.max_health().shield) {
            unpowered_cycle_kept = true;
        }
    }
    check(unpowered_cycle_kept,
          "unpowered beam stays in its cycle while waiting for capacitor");
    check_near(target.health().shield, target.max_health().shield, 0.01f,
               "unpowered beam does not damage the target");

    run_steps(owner, 40);
    check(target.health().shield < target.max_health().shield,
          "beam fires once the capacitor recharges");
}

void test_repair_modules(const ship_class_def& cls,
                         null_renderer& renderer) {
    const weapon_def* shield_restorer = find_weapon("shield_restorer_s");
    const weapon_def* armor_repairer = find_weapon("armor_repairer_s");
    check(shield_restorer != nullptr, "shield restorer is in the catalog");
    check(armor_repairer != nullptr, "armor repairer is in the catalog");
    if (!shield_restorer || !armor_repairer) {
        return;
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        check(unit.install_weapon(0, *shield_restorer),
              "shield restorer fits slot zero");
        unit.take_damage(200.0f);
        const float damaged = unit.health().shield;
        unit.update(kStep);
        check_near(unit.health().shield, damaged + shield_restorer->repair_amount,
                   0.01f, "shield restorer repairs the shield layer");
        check_near(unit.capacitor(),
                   unit.capacitor_max() - shield_restorer->capacitor_cost,
                   0.01f, "shield restorer spends its capacitor cost");
        const float after_repair = unit.health().shield;
        run_steps(unit, 10);
        check_near(unit.health().shield, after_repair, 0.01f,
                   "repair module waits for its cooldown");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        check(unit.install_weapon(0, *shield_restorer),
              "shield restorer fits an undamaged ship");
        unit.update(kStep);
        check_near(unit.health().shield, unit.max_health().shield, 0.01f,
                   "undamaged ship is not repaired past its shield");
        check_near(unit.capacitor(), unit.capacitor_max(), 0.01f,
                   "undamaged ship does not spend capacitor on repair");
        check(!unit.mount_at(0)->cycling(),
              "repair module is idle when its layer is full");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        check(unit.install_weapon(0, *armor_repairer),
              "armor repairer fits slot zero");
        unit.take_damage(unit.max_health().shield + 100.0f);
        const float damaged = unit.health().armor;
        unit.update(kStep);
        check_near(unit.health().armor, damaged + armor_repairer->repair_amount,
                   0.01f, "armor repairer repairs the armor layer");
        check_near(unit.capacitor(),
                   unit.capacitor_max() - armor_repairer->capacitor_cost,
                   0.01f, "armor repairer spends its capacitor cost");
    }
}

void test_overload_burnout(const ship_class_def& cls,
                           null_renderer& renderer) {
    const weapon_def* laser = find_weapon("pulse_laser_s");
    if (!laser) {
        return;
    }
    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
    check(owner.install_weapon(0, *laser), "laser installs for overload test");
    weapon_mount* mount = owner.mount_at(0);
    if (!mount) {
        return;
    }
    mount->toggle_overload();
    check(mount->overloaded(), "overload toggles on while online");
    owner.aim_at(target);

    int steps = 0;
    while (mount->online() && !mount->burned_out() && steps < 12000) {
        owner.update(kStep);
        target.repair_shield(10000.0f);
        target.repair_armor(10000.0f);
        steps++;
    }
    check(!mount->online(), "overload eventually burns the mount offline");
    check_near(mount->heat(), 1.0f, 0.001f,
               "burnout happens at full heat");
    check_near(mount->integrity(), 0.75f, 0.001f,
               "burnout removes one integrity step");
    check(!mount->burned_out(),
          "first burnout leaves the mount repairable");

    mount->toggle_online();
    check(!mount->online(),
          "hot mount cannot restart above the heat threshold");
    const ship_runtime_state weapon_snapshot = owner.runtime_state();
    ship restored_owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    check(restored_owner.install_weapon(0, *laser),
          "service mount installs for the restore check");
    restored_owner.restore_runtime_state(weapon_snapshot);
    const weapon_mount* restored_mount = restored_owner.mount_at(0);
    check(restored_mount != nullptr && !restored_mount->online()
              && fabsf(restored_mount->heat() - mount->heat()) < 1e-3f
              && fabsf(restored_mount->integrity() - mount->integrity())
                  < 1e-3f,
          "ship runtime state restores weapon heat and burnout");
    owner.clear_targets();
    run_steps(owner, 500);
    check(mount->heat() < 0.4f,
          "idle mount cools below the restart threshold");
    mount->toggle_online();
    check(mount->online(), "cooled mount can go online again");
}

void test_weapon_catalog_contracts() {
    const weapon_def* catalog = weapon_catalog();
    const int count = weapon_catalog_size();
    bool ids_valid = true;
    bool projectile_contract = true;
    bool beam_contract = true;
    bool utility_contract = true;

    for (int i = 0; i < count; i++) {
        const weapon_def& weapon = catalog[i];
        ids_valid = ids_valid
            && weapon.id != nullptr && weapon.id[0] != '\0'
            && weapon.name != nullptr && weapon.name[0] != '\0';
        switch (weapon.delivery) {
        case weapon_delivery::projectile:
            projectile_contract = projectile_contract
                && weapon.damage > 0.0f
                && weapon.range > 0.0f
                && weapon.cooldown > 0.0f
                && weapon.projectile_speed > 0.0f
                && weapon.projectile_radius > 0.0f
                && weapon.projectile_lifetime > 0.0f
                && weapon.projectile_lifetime * weapon.projectile_speed
                    >= weapon.range - 1e-3f;
            break;
        case weapon_delivery::beam: {
            const bool damage_ok = weapon.category == weapon_category::mining
                ? weapon.mining_yield > 0 && weapon.damage == 0.0f
                : weapon.damage > 0.0f && weapon.mining_yield == 0;
            beam_contract = beam_contract
                && damage_ok
                && weapon.range > 0.0f
                && weapon.cooldown > 0.0f
                && weapon.beam_width > 0.0f
                && weapon.barrel_count > 0;
            break;
        }
        case weapon_delivery::utility:
            utility_contract = utility_contract
                && weapon.range > 0.0f
                && weapon.cooldown > 0.0f
                && (weapon.repair == repair_layer::none
                    || weapon.repair_amount > 0.0f);
            break;
        }
    }

    check(count > 0 && ids_valid,
          "weapon catalog entries carry non-empty ids and names");
    check(projectile_contract,
          "projectile weapons cover their range before their shots expire");
    check(beam_contract, "beam weapons declare valid beam and barrel fields");
    check(utility_contract,
          "utility weapons declare valid range, cooldown and repair fields");
}

void test_projectile_weapon(const ship_class_def& cls,
                            null_renderer& renderer) {
    const weapon_def* cannon = find_weapon("autocannon_s");
    check(cannon != nullptr, "autocannon is in the catalog");
    if (!cannon) {
        return;
    }

    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
    check(owner.install_weapon(0, *cannon),
          "autocannon fits the first small hardpoint");
    weapon_mount* mount = owner.mount_at(0);
    check(mount != nullptr, "mounted autocannon is reachable");
    if (!mount) {
        return;
    }
    check(mount->def().delivery == weapon_delivery::projectile,
          "autocannon uses projectile delivery");

    owner.aim_at(target);
    run_steps(owner, 30);
    check(!mount->cycling(),
          "projectile weapon does not cycle before the lock completes");
    check_near(target.health().shield, target.max_health().shield, 0.01f,
               "projectile deals no damage before the lock completes");

    run_steps(owner, 220);
    check(mount->cycling(),
          "projectile weapon cycles while its target is engaged");
    check(target.health().shield < target.max_health().shield,
          "projectile fire reaches and damages the shield");
    check_near(target.health().armor, target.max_health().armor, 0.01f,
               "shield absorbs the projectile hit before armor");
}

void test_projectile_retains_launch_target(const ship_class_def& cls,
                                           null_renderer& renderer) {
    const weapon_def* cannon = find_weapon("autocannon_s");
    check(cannon != nullptr,
          "autocannon is available for the launch-target regression");
    if (!cannon) {
        return;
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship first(renderer, cls, { 0.0f, 0.0f, -600.0f }, 0.0f);
        ship second(renderer, cls, { 400.0f, 0.0f, 0.0f }, 0.0f);
        check(owner.install_weapon(0, *cannon),
              "autocannon fits for the focus-switch regression");
        owner.aim_at(first);
        run_steps(owner, 155);
        check(owner.is_locked(&first),
              "first target is locked before the focus switch");
        check_near(first.health().shield, first.max_health().shield, 0.01f,
                   "first volley is still in flight before the focus switch");

        owner.aim_at(second);
        run_steps(owner, 180);
        check(first.health().shield < first.max_health().shield,
              "in-flight projectiles still damage the launch target after switching focus");
        check_near(second.health().shield, second.max_health().shield, 0.01f,
                   "switching focus does not redirect in-flight projectiles to the new target");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 0.0f, 0.0f, -600.0f }, 0.0f);
        check(owner.install_weapon(0, *cannon),
              "autocannon fits for the clear-target regression");
        owner.aim_at(target);
        run_steps(owner, 155);
        check_near(target.health().shield, target.max_health().shield, 0.01f,
                   "first volley is still in flight before clearing focus");
        owner.clear_aim();
        run_steps(owner, 180);
        check(target.health().shield < target.max_health().shield,
              "clearing focus does not cancel damage from already-fired projectiles");
    }
}

void test_self_destruction_cleanup(const ship_class_def& cls,
                                   null_renderer& renderer) {
    ship hunter(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship target_a(renderer, cls, { 100.0f, 0.0f, -200.0f }, 0.0f);
    ship target_b(renderer, cls, { -100.0f, 0.0f, -200.0f }, 0.0f);
    hunter.aim_at(target_a);
    hunter.aim_at(target_b);
    check(hunter.lock_count() == 2 && hunter.current_target() == &target_b,
          "ship holds locks and a current target before destruction");

    const ship_durability max = hunter.max_health();
    hunter.take_damage(max.shield + max.armor + max.structure + 10.0f);
    check(hunter.destroyed(), "ship is destroyed by lethal damage");
    const Vector3 resting = hunter.position();

    hunter.update(kStep);
    check(hunter.lock_count() == 0,
          "destroyed ship clears all outgoing locks");
    check(hunter.current_target() == nullptr,
          "destroyed ship clears its current target");
    check(hunter.destroyed(),
          "destroyed ship remains destroyed after update");
    for (int i = 0; i < 30; i++) {
        hunter.update(kStep);
    }
    check(hunter.lock_count() == 0 && hunter.current_target() == nullptr,
          "destroyed ship does not regain targets over time");
    check(Vector3Distance(hunter.position(), resting) < 1e-4f,
          "destroyed ship does not move under idle navigation");
}

void test_turret_arc_and_online_gating(const ship_class_def& cls,
                                       null_renderer& renderer) {
    const weapon_def* laser = find_weapon("pulse_laser_s");
    if (!laser) {
        return;
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 0.0f, 200.0f, 0.0f }, 0.0f);
        check(owner.install_weapon(0, *laser),
              "laser installs for pitch arc check");
        weapon_mount* mount = owner.mount_at(0);
        if (!mount) {
            return;
        }
        owner.aim_at(target);
        run_steps(owner, 170);
        check(owner.is_locked(&target),
              "overhead target lock still completes");
        check(!mount->cycling(),
              "weapon does not cycle when target is outside its pitch arc");
        check_near(target.health().shield, target.max_health().shield, 0.01f,
                   "out-of-arc target takes no damage");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
        check(owner.install_weapon(0, *laser),
              "laser installs for online toggle check");
        weapon_mount* mount = owner.mount_at(0);
        if (!mount) {
            return;
        }
        owner.aim_at(target);
        run_steps(owner, 170);
        check(mount->cycling(),
              "weapon cycles while engaged and online");
        const float damaged_shield = target.health().shield;
        check(damaged_shield < target.max_health().shield,
              "online weapon damages the target");

        mount->toggle_online();
        check(!mount->online(), "toggle_online takes the mount offline");
        check(!mount->overloaded(), "offline mount clears overload state");
        mount->toggle_overload();
        check(!mount->overloaded(),
              "offline mount cannot enable overload");
        owner.update(kStep);
        check(!mount->cycling(), "offline mount stops cycling");
        run_steps(owner, 120);
        check_near(target.health().shield, damaged_shield, 0.01f,
                   "offline mount deals no further damage");

        mount->toggle_online();
        check(mount->online(),
              "toggle_online brings the mount back online");
        run_steps(owner, 5);
        check(target.health().shield < damaged_shield,
              "restarted mount fires again once online");
    }
}

void test_shield_bubble_lifecycle() {
    {
        shield_bubble bubble;
        check(!bubble.active(), "shield bubble starts inactive");
        bubble.update(1.0f);
        check(!bubble.active(),
              "unused shield bubble stays inactive after update");

        bubble.hit(Vector3 { 1.0f, 0.0f, 0.0f },
                   Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f);
        check(bubble.active(), "shield bubble becomes active after a hit");
        bubble.update(0.45f);
        check(bubble.active(), "shield bubble is active at half its lifetime");
        bubble.update(0.44f);
        check(bubble.active(),
              "shield bubble is active just under its lifetime");
        bubble.update(0.02f);
        check(!bubble.active(), "shield bubble expires after its lifetime");
    }

    {
        shield_bubble bubble;
        bubble.hit(Vector3 { 0.0f, 0.0f, 0.0f },
                   Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f);
        check(!bubble.active(), "hit at the shield center is ignored");

        bubble.set_half_extents(Vector3 { 2.0f, 4.0f, 6.0f });
        check_near(bubble.radii().x, 3.1f, 1e-3f,
                   "shield padding scales the x radius");
        check_near(bubble.radii().y, 6.2f, 1e-3f,
                   "shield padding scales the y radius");
        check_near(bubble.radii().z, 9.3f, 1e-3f,
                   "shield padding scales the z radius");

        bubble.set_half_extents(Vector3 { 0.0f, 0.0f, 0.0f });
        check_near(bubble.radii().x, 0.5f, 1e-3f,
                   "shield radius has a minimum on x");
        check_near(bubble.radii().y, 0.5f, 1e-3f,
                   "shield radius has a minimum on y");
        check_near(bubble.radii().z, 0.5f, 1e-3f,
                   "shield radius has a minimum on z");
    }
}

void test_locks_yaw_and_align(const ship_class_def& cls,
                              null_renderer& renderer) {
    {
        ship hunter(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target_a(renderer, cls, { 100.0f, 0.0f, -200.0f }, 0.0f);
        ship target_b(renderer, cls, { -100.0f, 0.0f, -200.0f }, 0.0f);

        hunter.aim_at(target_a);
        check(hunter.lock_count() == 1,
              "aiming at a ship creates one outgoing lock");
        hunter.aim_at(target_a);
        check(hunter.lock_count() == 1,
              "aiming at the same ship does not duplicate the lock");
        hunter.aim_at(target_b);
        check(hunter.lock_count() == 2,
              "a second ship adds another outgoing lock");
        check(hunter.current_target() == &target_b,
              "aiming switches the current target");

        run_steps(hunter, 75);
        check_near(hunter.lock_progress(&target_a), 0.5f, 0.02f,
                   "first lock reaches half progress");
        check_near(hunter.lock_progress(&target_b), 0.5f, 0.02f,
                   "second lock acquires in parallel");
        check(!hunter.is_locked(&target_a) && !hunter.is_locked(&target_b),
              "locks are still open at half progress");
        run_steps(hunter, 80);
        check(hunter.is_locked(&target_a) && hunter.is_locked(&target_b),
              "both locks complete after the acquire time");

        hunter.aim_at(target_a);
        const ship_durability max_a = target_a.max_health();
        target_a.take_damage(
            max_a.shield + max_a.armor + max_a.structure + 10.0f);
        check(target_a.destroyed(), "target is destroyed by lethal damage");
        hunter.update(kStep);
        check(hunter.lock_count() == 1,
              "destroyed target's lock is removed");
        check(hunter.lock_target(0) == &target_b,
              "remaining lock still points at the live target");
        check(hunter.current_target() == nullptr,
              "current target clears when its lock target dies");
    }

    {
        ship hunter(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
        hunter.aim_at(target);
        run_steps(hunter, 160);
        check(hunter.is_locked(&target),
              "hunter locks a target before it warps");
        const ship_durability before_warp = target.health();
        target.set_warping(true);
        target.take_damage(5000.0f);
        check_near(target.health().shield, before_warp.shield, 0.01f,
                   "warping ships ignore incoming damage");
        hunter.update(kStep);
        check(hunter.lock_count() == 0 && hunter.current_target() == nullptr,
              "starting warp drops existing locks on the warping ship");
        hunter.aim_at(target);
        check(hunter.lock_count() == 0,
              "warping ships cannot be locked again");
        target.set_warping(false);
        hunter.aim_at(target);
        check(hunter.lock_count() == 1,
              "a ship can be locked again after warp protection ends");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.set_yaw_deg(190.0f);
        check_near(unit.yaw_deg(), -170.0f, 1e-4f,
                   "yaw wraps above 180 degrees");
        unit.set_yaw_deg(-190.0f);
        check_near(unit.yaw_deg(), 170.0f, 1e-4f,
                   "yaw wraps below -180 degrees");

        unit.set_yaw_deg(170.0f);
        check(unit.align_yaw_to(-170.0f, 30.0f, 1.0f),
              "yaw alignment takes the short path across the wrap");
        check_near(unit.yaw_deg(), -170.0f, 1e-4f,
                   "yaw alignment lands on the wrapped target");

        unit.set_yaw_deg(175.0f);
        const bool aligned = unit.align_yaw_to(-175.0f, 30.0f, 0.25f);
        check(!aligned, "partial yaw alignment does not snap early");
        check_near(unit.yaw_deg(), -177.5f, 1e-3f,
                   "partial yaw alignment steps across 180 degrees");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, cls, { 100.0f, 0.0f, 0.0f }, 0.0f);
        unit.order_align_to(target);
        check(unit.navigation_mode() == nav_mode::fly_to,
              "align_to issues a fly_to course");
        const float start_distance =
            Vector3Distance(unit.position(), target.aim_point());
        const float goal_distance =
            Vector3Distance(unit.position(), unit.navigation().point);
        check_near(goal_distance, start_distance + cls.length * 10.0f, 0.05f,
                   "align_to overshoots by ten hull lengths");
        check(Vector3Distance(unit.navigation().point, target.aim_point())
                  > 100.0f,
              "align_to aim point lies beyond the target");

        ship nearby(renderer, cls, target.aim_point(), 0.0f);
        nearby.order_align_to(target);
        check(nearby.navigation_mode() == nav_mode::idle,
              "align_to ignores a coincident target");
    }
}

void test_combat_feed(const ship_class_def& cls, null_renderer& renderer) {
    const weapon_def* laser = find_weapon("pulse_laser_s");
    const weapon_def* autocannon = find_weapon("autocannon_s");
    if (!laser || !autocannon) {
        return;
    }

    combat_feed& feed = combat_feed::singleton();
    ship player(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship npc_a(renderer, cls, { 100.0f, 0.0f, 0.0f }, 0.0f);
    ship npc_b(renderer, cls, { 200.0f, 0.0f, 0.0f }, 0.0f);
    ship npc_c(renderer, cls, { 300.0f, 0.0f, 0.0f }, 0.0f);
    feed.clear();
    feed.set_player(&player);

    auto hit = [](const ship* attacker, const ship* victim,
                  const weapon_def* weapon, float damage,
                  hit_quality quality) {
        return combat_hit { attacker, victim, weapon, damage, quality };
    };

    feed.report(hit(&npc_a, &npc_b, laser, 10.0f, hit_quality::normal));
    check(feed.lines().empty(), "combat feed ignores NPC-versus-NPC hits");
    feed.report(hit(nullptr, &player, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&player, nullptr, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&player, &npc_a, laser, 0.0f, hit_quality::normal));
    check(feed.lines().empty(),
          "combat feed ignores null participants and zero damage");

    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::lightly));
    feed.report(hit(&player, &npc_b, laser, 20.0f, hit_quality::normal));
    feed.report(hit(&player, &npc_a, laser, 5.0f, hit_quality::heavily));
    check(feed.lines().size() == 2,
          "repeated hit merges instead of adding a line");
    check(feed.lines()[0].victim == &npc_b,
          "merged line moves to the newest position");
    const combat_line& merged = feed.lines()[1];
    check(merged.victim == &npc_a && merged.count == 2
              && merged.damage > 14.9f && merged.damage < 15.1f,
          "merged line accumulates count and damage");
    check(merged.quality == hit_quality::heavily,
          "merged line keeps the strongest hit quality");

    feed.clear();
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    feed.update(0.7f);
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    check(feed.lines().size() == 2,
          "hit after the merge window starts a new line");

    feed.clear();
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    for (int i = 0; i < 4; i++) {
        feed.update(0.4f);
        feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    }
    check(feed.lines().size() == 1 && feed.lines()[0].count == 5,
          "recent hits keep merging under the age cap");
    feed.update(0.5f);
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    check(feed.lines().size() == 2,
          "hits stop merging once the line exceeds max age");

    feed.clear();
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&player, &npc_b, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&player, &npc_c, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&npc_a, &player, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&npc_b, &player, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&npc_c, &player, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&player, &npc_a, autocannon, 10.0f, hit_quality::normal));
    check(feed.lines().size() == 6, "combat feed caps at six lines");
    check(feed.lines().front().victim == &npc_b
              && feed.lines().front().attacker == &player
              && feed.lines().back().weapon == autocannon,
          "combat feed drops the oldest line when full");

    feed.clear();
    feed.report(hit(&player, &npc_a, laser, 10.0f, hit_quality::normal));
    feed.report(hit(&npc_a, &player, autocannon, 10.0f, hit_quality::normal));
    feed.update(2.9f);
    check(feed.lines().size() == 2,
          "combat lines survive just under their lifetime");
    feed.update(0.2f);
    check(feed.lines().empty(), "combat lines expire after their lifetime");

    const drone_def* light = find_drone("light_drone");
    if (light) {
        const ship_durability full {
            light->shield, light->armor, light->structure
        };
        drone unit(renderer, *light, player, { 0.0f, 0.0f, 0.0f }, 0.0f,
                   full, 1.0f, 1.0f, 1.0f, 0.0f);
        feed.clear();
        combat_hit drone_hit;
        drone_hit.attacker_entity = &unit;
        drone_hit.attacker_label = light->name;
        drone_hit.attacker_player_owned = true;
        drone_hit.victim = &npc_a;
        drone_hit.damage = 6.0f;
        feed.report(drone_hit);
        feed.report(drone_hit);
        check(feed.lines().size() == 1 && feed.lines()[0].count == 2
                  && feed.lines()[0].attacker_label == light->name,
              "drone damage lines merge per drone");
        combat_hit retaliation;
        retaliation.attacker = &npc_a;
        retaliation.weapon = laser;
        retaliation.victim_entity = &unit;
        retaliation.victim_label = light->name;
        retaliation.victim_player_owned = true;
        retaliation.damage = 16.0f;
        feed.report(retaliation);
        check(feed.lines().size() == 2
                  && feed.lines()[1].victim_label == light->name
                  && feed.lines()[1].victim_player_owned,
              "hits on player drones are reported as incoming");
    }

    feed.set_player(nullptr);
    feed.clear();
}

}

void test_model_mesh_picking(null_renderer& renderer) {
    model_object station(
        renderer, "assets/models/station.glb", 1956.0f,
        { 0.0f, 0.0f, 0.0f }, 0.0f);
    check(station.loaded(), "station model loads for mesh picking checks");
    if (!station.loaded()) {
        return;
    }

    const Vector3 miss_from { -191.3055f, 303.4337f, 198.8593f };
    const Vector3 miss_to { 997.2592f, -305.0821f, -335.6453f };
    check(station.blocks_line(miss_from, miss_to),
          "station bounding box accepts a segment through its empty space");
    check(!station.hits_mesh(miss_from, miss_to),
          "station mesh picking ignores empty space inside its bounds");

    const Vector3 hit_from { -455.7215f, 304.5663f, -318.8291f };
    const Vector3 hit_to { -608.4459f, -248.7973f, -93.3436f };
    check(station.hits_mesh(hit_from, hit_to),
          "station mesh picking still hits the actual hull");
}

void test_mining_lasers_and_asteroids(const ship_class_def& cls,
                                      null_renderer& renderer) {
    const weapon_size sizes[] = {
        weapon_size::small, weapon_size::medium,
        weapon_size::large, weapon_size::capital
    };
    const char* ids[] = {
        "mining_laser_s", "mining_laser_m",
        "mining_laser_l", "mining_laser_c"
    };
    bool tiers_ok = true;
    for (int i = 0; i < 4; i++) {
        const weapon_def* mining = find_weapon(ids[i]);
        tiers_ok = tiers_ok && mining != nullptr
            && mining->category == weapon_category::mining
            && mining->delivery == weapon_delivery::beam
            && mining->size == sizes[i]
            && mining->mining_yield > 0;
    }
    check(tiers_ok, "every weapon tier has a beam mining laser");

    asteroid_field field(renderer, 0x5eed1234u);
    const std::vector<asteroid_rock*>& rocks = field.mineable_rocks();
    check(rocks.size() == 8, "asteroid field exposes its eight large rocks");
    if (rocks.size() != 8) {
        return;
    }
    bool reserves_ok = true;
    for (const asteroid_rock* rock : rocks) {
        reserves_ok = reserves_ok && rock != nullptr
            && rock->reserve > 0 && rock->max_reserve == rock->reserve
            && !rock->destroyed() && rock->listed;
    }
    check(reserves_ok, "large asteroids start with finite reserves");

    {
        const asteroid_rock* rock = rocks[0];
        const float radius = rock->radius();
        const Vector3 from {
            rock->position.x + radius * 1.15f,
            rock->position.y,
            rock->position.z - 1000.0f
        };
        const Vector3 to {
            from.x, from.y, rock->position.z + 1000.0f
        };
        check(rock->blocks_line(from, to),
              "asteroid pick sphere covers the rendered rock rim");
    }

    asteroid_field same_seed(renderer, 0x5eed1234u);
    bool deterministic = same_seed.mineable_rocks().size() == rocks.size();
    for (size_t i = 0; deterministic && i < rocks.size(); i++) {
        deterministic = same_seed.mineable_rocks()[i]->ore == rocks[i]->ore
            && same_seed.mineable_rocks()[i]->max_reserve
                == rocks[i]->max_reserve;
    }
    check(deterministic, "asteroid ore types and reserves are seed-deterministic");

    asteroid_field saved_field(renderer, 0x5eed1234u);
    asteroid_rock* saved_rock = saved_field.mineable_rocks()[0];
    const int saved_start = saved_rock->reserve;
    saved_rock->extract_ore(4);
    asteroid_field restored_field(renderer, 0x5eed1234u);
    restored_field.restore_state(saved_field.export_state());
    check(restored_field.mineable_rocks()[0]->reserve == saved_start - 4,
          "field state restores the mined reserve");

    const weapon_def* mining_s = find_weapon("mining_laser_s");
    if (!mining_s) {
        return;
    }
    asteroid_rock* rock = rocks[0];
    ship miner(renderer, cls, Vector3Add(rock->position,
                                         Vector3 { 600.0f, 0.0f, 0.0f }),
               0.0f);
    check(miner.install_weapon(0, *mining_s),
          "small mining laser fits a small hardpoint");
    check(miner.has_mining_weapon(),
          "ship reports an equipped mining laser");
    int delivered = 0;
    const char* expected_ore = ore_for(rock->ore)->id;
    miner.set_ore_callback([&](const char* ore_id, int amount) {
        if (ore_id && ore_id == expected_ore) {
            delivered += amount;
        }
    });
    miner.aim_at(*rock);
    run_steps(miner, 170);
    check(miner.is_locked(rock), "mining laser locks onto an asteroid");
    check(rock->reserve < rock->max_reserve,
          "mining beam drains the asteroid reserve");
    check(delivered > 0, "mined ore is delivered to the ship");

    asteroid_rock* untouched = rocks[1];
    ship gunner(renderer, cls, Vector3Add(untouched->position,
                                          Vector3 { 600.0f, 0.0f, 0.0f }),
                0.0f);
    const weapon_def* laser = find_weapon("pulse_laser_s");
    check(laser != nullptr && gunner.install_weapon(0, *laser),
          "ordinary laser mounts for the asteroid gating check");
    check(!gunner.has_mining_weapon(),
          "ordinary weapons do not count as a mining laser");
    int unexpected = 0;
    gunner.set_ore_callback([&](const char*, int amount) {
        unexpected += amount;
    });
    const int before = untouched->reserve;
    gunner.aim_at(*untouched);
    run_steps(gunner, 160);
    check(untouched->reserve == before && unexpected == 0,
          "non-mining weapons cannot attack asteroids");

    ship victim(renderer, cls, Vector3Add(rock->position,
                                          Vector3 { 0.0f, 0.0f, 300.0f }),
                0.0f);
    miner.aim_at(victim);
    const float shield_before = victim.health().shield;
    run_steps(miner, 160);
    check_near(victim.health().shield, shield_before, 0.01f,
               "mining lasers do not damage ships");

    check(target_list::is_lockable(*rocks[2], &miner),
          "asteroids are lockable with a mining laser");
    ship bare(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    check(!target_list::is_lockable(*rocks[2], &bare),
          "asteroids cannot be locked without a mining laser");

    miner.order_approach(*rock);
    check(miner.navigation().mode == nav_mode::approach
              && miner.navigation().target == rock,
          "approach accepts asteroid targets");
    miner.order_orbit(*rock);
    check(miner.navigation().mode == nav_mode::orbit
              && miner.navigation().target == rock
              && miner.navigation().range > rock->marker_length(),
          "orbit accepts asteroid targets and scales from their size");
    miner.order_keep_at_range(*rock);
    check(miner.navigation().mode == nav_mode::keep_range
              && miner.navigation().target == rock
              && miner.navigation().range > rock->marker_length(),
          "keep-at-range accepts asteroid targets");
    miner.order_align_to(*rock);
    check(miner.navigation().mode == nav_mode::fly_to
              && miner.navigation().target == nullptr,
          "align-to accepts asteroid targets");

    target_list list;
    list.set_visible(true);
    list.update({}, rocks, nullptr, { 0.0f, 0.0f, 0.0f }, &miner);
    check(list.row_count() == 8,
          "target list shows the eight large asteroids");

    const int full_reserve = rocks[3]->reserve;
    check(rocks[3]->extract_ore(full_reserve) == full_reserve,
          "extracting the whole reserve yields the remaining ore");
    check(rocks[3]->destroyed() && rocks[3]->reserve == 0
              && rocks[3]->respawn_remaining == kAsteroidRespawnSeconds,
          "depleted asteroids are destroyed and start their respawn timer");
    list.update({}, rocks, nullptr, { 0.0f, 0.0f, 0.0f }, &miner);
    check(list.row_count() == 7,
          "depleted asteroids disappear from the target list");
    field.update(kAsteroidRespawnSeconds - 1.0f);
    check(rocks[3]->destroyed(),
          "asteroids stay depleted until their respawn timer expires");
    field.update(1.0f);
    check(!rocks[3]->destroyed()
              && rocks[3]->reserve == rocks[3]->max_reserve
              && rocks[3]->respawn_remaining == 0.0f,
          "asteroids refill to full reserve after the respawn timer");
    list.update({}, rocks, nullptr, { 0.0f, 0.0f, 0.0f }, &miner);
    check(list.row_count() == 8,
          "respawned asteroids return to the target list");
    list.set_visible(false);

    asteroid_field waiting_field(renderer, 0x5eed1234u);
    asteroid_rock* waiting = waiting_field.mineable_rocks()[0];
    const int waiting_full = waiting->reserve;
    waiting->extract_ore(waiting_full);
    asteroid_field_state waiting_state = waiting_field.export_state();
    check(waiting_state.changes.size() == 1
              && waiting_state.changes[0].reserve == 0
              && waiting_state.changes[0].respawn_remaining
                  == kAsteroidRespawnSeconds,
          "depleted asteroid state exports its respawn timer");
    advance_asteroid_field_state(waiting_state, 120.0f);
    check_near(waiting_state.changes[0].respawn_remaining, 180.0f, 1e-4f,
               "saved respawn timers advance with elapsed time");
    asteroid_field waiting_restored(renderer, 0x5eed1234u);
    waiting_restored.restore_state(waiting_state);
    check(waiting_restored.mineable_rocks()[0]->destroyed()
              && waiting_restored.mineable_rocks()[0]->respawn_remaining
                  == 180.0f,
          "restoring a depleted asteroid keeps its remaining timer");
    advance_asteroid_field_state(waiting_state, 180.0f);
    waiting_restored.restore_state(waiting_state);
    check(!waiting_restored.mineable_rocks()[0]->destroyed()
              && waiting_restored.mineable_rocks()[0]->reserve
                  == waiting_full,
          "expired respawn timers refill asteroids on restore");

    ship damaged(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    damaged.take_damage(123.0f);
    damaged.consume_capacitor(50.0f);
    ship restored_ship(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    restored_ship.restore_runtime_state(damaged.runtime_state());
    check(restored_ship.health().shield == damaged.health().shield
              && restored_ship.health().armor == damaged.health().armor
              && restored_ship.health().structure == damaged.health().structure
              && restored_ship.capacitor() == damaged.capacitor(),
          "ship runtime state restores durability and capacitor");
    ship dead_probe(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    dead_probe.take_damage(100000.0f);
    ship restored_dead(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    restored_dead.restore_runtime_state(dead_probe.runtime_state());
    check(restored_dead.destroyed(),
          "ship runtime state keeps a destroyed ship destroyed");
}

void test_lock_timing_by_ship_state() {
    const ship_class_def* corvette = find_ship_class("corvette_glb");
    const ship_class_def* battleship = find_ship_class("battleship");
    const ship_class_def* titan = find_ship_class("titan_blockout");
    check(corvette && battleship && titan,
          "lock timing classes exist in the catalog");
    if (!corvette || !battleship || !titan) {
        return;
    }
    const float corvette_time = target_lock_seconds(
        corvette->scan_resolution, corvette->signature_radius);
    check_near(corvette_time, target_lock::kMinAcquireSeconds, 0.01f,
               "corvette locks a corvette at the minimum acquire time");
    const float battleship_time = target_lock_seconds(
        battleship->scan_resolution, corvette->signature_radius);
    check(battleship_time > corvette_time,
          "a battleship takes longer than a corvette to lock a corvette");
    const float titan_time = target_lock_seconds(
        titan->scan_resolution, corvette->signature_radius);
    check(titan_time > battleship_time
              && titan_time <= target_lock::kMaxAcquireSeconds + 0.01f,
          "a titan locks slowest and is clamped to the maximum");
    const float corvette_on_titan = target_lock_seconds(
        corvette->scan_resolution, titan->signature_radius);
    check(corvette_on_titan <= corvette_time + 0.01f,
          "a larger target never makes the lock slower");
}

void test_wreck_behavior(const ship_class_def& cls, null_renderer& renderer) {
    wreck hull(renderer, cls, { 4.0f, 1.0f, -2.0f }, 25.0f,
               { cargo_entry { "iron_ingot", 2 } },
               { cargo_entry { "metal_scraps", 4 } });
    check(!hull.destroyed() && hull.has_cargo(),
          "a fresh wreck keeps its loot");
    check(hull.kind() == target_kind::wreck
              && TextIsEqual(hull.target_type(), "WRECK"),
          "wrecks are their own targetable kind");
    const std::vector<cargo_entry> looted = hull.take_cargo();
    check(looted.size() == 1 && looted[0].count == 2
              && !hull.has_cargo(),
          "looting moves the wreck cargo out");
    const std::vector<cargo_entry> salvaged = hull.take_salvage();
    check(salvaged.size() == 1 && salvaged[0].count == 4
              && hull.destroyed(),
          "salvaging collects salvage and removes the wreck");
    check(hull.take_salvage().empty(),
          "a salvaged wreck cannot be salvaged twice");

    const ship_class_def* capsule = find_ship_class("capsule");
    check(capsule && !capsule->hangar_ship && capsule->hardpoints.empty(),
          "capsule class has no hardpoints and stays out of the hangar");
    if (capsule) {
        model_object pod_model(renderer, capsule->model_path,
                               capsule->model_target_length, { 0.0f, 0.0f, 0.0f });
        check(pod_model.loaded(), "capsule model asset loads");
    }
}

void test_drone_combat(const ship_class_def& cls, null_renderer& renderer) {
    const drone_def* light = find_drone("light_drone");
    check(light != nullptr, "light drone definition is available");
    if (!light) {
        return;
    }
    const ship_durability full {
        light->shield, light->armor, light->structure
    };

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        owner.set_relation(ship_relation::friendly);
        ship enemy(renderer, cls, { 0.0f, 0.0f, -150.0f }, 0.0f);
        enemy.set_relation(ship_relation::hostile);
        drone unit(renderer, *light, owner, { 25.0f, 0.0f, 0.0f }, 0.0f,
                   full, 1.0f, 1.0f, 1.0f, 0.0f);
        combat_feed::singleton().clear();
        combat_feed::singleton().set_player(&owner);
        check(unit.active_combatant()
                  && unit.kind() == target_kind::drone,
              "launched drone is an active targetable entity");
        unit.order_engage(enemy);
        const float enemy_shield = enemy.health().shield;
        for (int i = 0; i < 120; i++) {
            unit.update(kStep);
            enemy.update(kStep);
        }
        check(enemy.health().shield < enemy_shield,
              "engaged drone depletes its target's shield");
        check(Vector3Distance(unit.position(), { 25.0f, 0.0f, 0.0f })
                  > 0.1f,
              "drone maneuvers once ordered to engage");
        bool drone_feed_line = false;
        for (const combat_line& line : combat_feed::singleton().lines()) {
            if (line.attacker_label == light->name
                && line.attacker_player_owned
                && line.victim == &enemy) {
                drone_feed_line = true;
            }
        }
        check(drone_feed_line,
              "drone attacks are reported to the combat feed");
        combat_feed::singleton().set_player(nullptr);
        combat_feed::singleton().clear();

        unit.order_recall();
        for (int i = 0; i < 1200 && !unit.docked(); i++) {
            unit.update(kStep);
            owner.update(kStep);
        }
        check(unit.docked() && !unit.active_combatant(),
              "recall brings the drone back to its owner");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        owner.set_relation(ship_relation::friendly);
        drone wounded(renderer, *light, owner, { 10.0f, 0.0f, 0.0f }, 0.0f,
                      full, 1.0f, 1.0f, 1.0f, 0.0f);
        const ship_durability maximum = wounded.max_health();
        wounded.take_damage(
            maximum.shield + maximum.armor + maximum.structure + 1.0f);
        check(wounded.destroyed()
                  && wounded.health().shield == 0.0f
                  && wounded.health().structure == 0.0f,
              "drone is destroyed when its hull is depleted");
    }

    {
        ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        owner.set_relation(ship_relation::friendly);
        drone scaled(renderer, *light, owner, { 10.0f, 0.0f, 0.0f }, 0.0f,
                     full, 1.25f, 1.25f, 1.25f, 0.0f);
        check_near(scaled.max_health().shield, light->shield * 1.25f, 0.01f,
                   "drone HP scales with the durability multiplier");
        check_near(scaled.max_health().structure,
                   light->structure * 1.25f, 0.01f,
                   "drone structure scales with the durability multiplier");
    }

    {
        auto run_damage = [&](float damage_mult) {
            SetRandomSeed(2024);
            ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
            owner.set_relation(ship_relation::friendly);
            ship victim(renderer, cls, { 0.0f, 0.0f, -150.0f }, 0.0f);
            victim.set_relation(ship_relation::hostile);
            drone unit(renderer, *light, owner, { 0.0f, 0.0f, 0.0f }, 0.0f,
                       full, damage_mult, 1.0f, 1.0f, 0.0f);
            unit.order_engage(victim);
            for (int i = 0; i < 120; i++) {
                unit.update(kStep);
            }
            return victim.max_health().shield - victim.health().shield;
        };
        const float base_damage = run_damage(1.0f);
        const float boosted_damage = run_damage(2.0f);
        check(base_damage > 0.0f
                  && boosted_damage > base_damage * 1.5f,
              "drone damage scales with the damage multiplier");
    }

    {
        ship gunner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        gunner.set_relation(ship_relation::hostile);
        ship drone_owner(renderer, cls, { 0.0f, 0.0f, -140.0f }, 0.0f);
        drone_owner.set_relation(ship_relation::friendly);
        drone victim(renderer, *light, drone_owner,
                     { -20.0f, 0.0f, -150.0f }, 0.0f,
                     full, 1.0f, 1.0f, 1.0f, 0.0f);
        const weapon_def* laser = find_weapon("pulse_laser_s");
        check(laser != nullptr && gunner.install_weapon(0, *laser),
              "hostile ship fits a beam for the drone targeting check");
        if (laser) {
            combat_feed::singleton().clear();
            combat_feed::singleton().set_player(&drone_owner);
            gunner.aim_at(victim);
            for (int i = 0; i < 1800 && !victim.destroyed(); i++) {
                gunner.update(kStep);
                victim.update(kStep);
                drone_owner.update(kStep);
            }
            check(victim.health().shield < light->shield
                      || victim.health().armor < light->armor
                      || victim.health().structure < light->structure
                      || victim.destroyed(),
                  "hostile weapons can lock and damage a drone");
            bool incoming_line = false;
            for (const combat_line& line :
                 combat_feed::singleton().lines()) {
                if (line.victim_label == light->name
                    && line.victim_player_owned
                    && line.attacker == &gunner) {
                    incoming_line = true;
                }
            }
            check(incoming_line,
                  "hits on player drones reach the combat feed");
            combat_feed::singleton().set_player(nullptr);
            combat_feed::singleton().clear();
        }
    }
}

void test_mining_drones(const ship_class_def& cls, null_renderer& renderer) {
    const drone_def* mining = find_drone("mining_drone");
    check(mining && mining->role == drone_role::mining,
          "mining drone definition is available");
    if (!mining) {
        return;
    }

    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    owner.set_relation(ship_relation::friendly);
    int delivered = 0;
    const char* delivered_id = nullptr;
    owner.set_ore_callback([&](const char* ore_id, int amount) {
        delivered_id = ore_id;
        delivered += amount;
    });
    asteroid_rock rock;
    rock.position = { 0.0f, 0.0f, 40.0f };
    rock.scale = { 8.0f, 8.0f, 8.0f };
    rock.reserve = 1000;
    rock.max_reserve = 1000;
    rock.ore = ore_kind::iron;

    const ship_durability full {
        mining->shield, mining->armor, mining->structure
    };
    drone unit(renderer, *mining, owner, { 0.0f, 0.0f, 40.0f }, 0.0f,
               full, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    unit.order_mine(rock);
    check(unit.task() == drone_task::mining,
          "mining drone starts a mining task on an asteroid");
    unit.update(1.0f);
    check(rock.reserve == 996
              && unit.task() == drone_task::mining
              && unit.mine_progress_fraction() > 0.0f,
          "mining drone extracts ore in small ticks and stores it");
    for (int i = 0; i < 59; i++) {
        unit.update(1.0f);
    }
    check(rock.reserve == 760 && unit.task() == drone_task::hauling,
          "mining drone returns to unload once its hold is full");
    for (int i = 0; i < 20 && delivered == 0; i++) {
        unit.update(0.2f);
    }
    check(delivered == 240 && delivered_id
              && TextIsEqual(delivered_id, "iron_ore"),
          "mining drone unloads ore into the owner hold");
    check(unit.task() == drone_task::mining,
          "mining drone resumes mining after unloading");

    for (int i = 0; i < 30; i++) {
        unit.update(1.0f);
    }
    unit.order_recall();
    check(unit.task() == drone_task::returning,
          "recall interrupts the mining cycle");
    for (int i = 0; i < 60 && !unit.docked(); i++) {
        unit.update(0.2f);
    }
    check(unit.docked() && delivered > 240 && delivered < 480,
          "recall returns partial-cycle ore before docking");

    ship owner2(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    int boosted = 0;
    owner2.set_ore_callback([&](const char*, int amount) {
        boosted += amount;
    });
    asteroid_rock rock2 = rock;
    rock2.reserve = 1000;
    drone boosted_unit(renderer, *mining, owner2,
                       { 0.0f, 0.0f, 40.0f }, 0.0f,
                       full, 1.0f, 1.0f, 1.0f, 0.0f, 1.875f);
    boosted_unit.order_mine(rock2);
    for (int i = 0; i < 60; i++) {
        boosted_unit.update(1.0f);
    }
    for (int i = 0; i < 20 && boosted == 0; i++) {
        boosted_unit.update(0.2f);
    }
    check(boosted == 450 && rock2.reserve == 550,
          "mining yield scales with skill multipliers");

    ship owner3(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    int depleted_delivered = 0;
    const char* depleted_id = nullptr;
    owner3.set_ore_callback([&](const char* ore_id, int amount) {
        depleted_id = ore_id;
        depleted_delivered += amount;
    });
    asteroid_rock rock3 = rock;
    rock3.reserve = 10;
    rock3.max_reserve = 10;
    drone depleted_unit(renderer, *mining, owner3,
                        { 0.0f, 0.0f, 40.0f }, 0.0f,
                        full, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    depleted_unit.order_mine(rock3);
    depleted_unit.update(1.0f);
    depleted_unit.update(1.0f);
    check(rock3.reserve == 2 && depleted_unit.task() == drone_task::mining,
          "mining drone keeps ticking while the rock still has ore");
    depleted_unit.update(1.0f);
    check(rock3.reserve == 0
              && depleted_unit.task() == drone_task::hauling,
          "a depleted rock sends the mining drone back with stored ore");
    for (int i = 0; i < 20 && depleted_delivered == 0; i++) {
        depleted_unit.update(0.2f);
    }
    check(depleted_delivered == 10 && depleted_id
              && TextIsEqual(depleted_id, "iron_ore")
              && depleted_unit.task() == drone_task::escort,
          "ore from a depleted rock is unloaded before the drone idles");
}

void test_projectile_aim_and_lead(null_renderer& renderer) {
    const ship_class_def* owner_cls = find_ship_class("battleship");
    const ship_class_def* target_cls = find_ship_class("corvette_glb");
    const weapon_def* railgun = find_weapon("railgun_c");
    check(owner_cls && target_cls && railgun,
          "capital railgun fixture classes and weapon exist");
    if (!owner_cls || !target_cls || !railgun) {
        return;
    }
    int large_slot = -1;
    for (int i = 0; i < static_cast<int>(owner_cls->hardpoints.size()); i++) {
        if (owner_cls->hardpoints[static_cast<size_t>(i)].size
            == weapon_size::large) {
            large_slot = i;
            break;
        }
    }
    check(large_slot >= 0,
          "battleship exposes a large hardpoint for the capital railgun");
    if (large_slot < 0) {
        return;
    }

    {
        ship owner(renderer, *owner_cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, *target_cls, { 0.0f, 0.0f, -300.0f }, 0.0f);
        check(owner.install_weapon(large_slot, *railgun),
              "capital railgun fits a large hardpoint");
        owner.aim_at(target);
        bool shield_depleted = false;
        float armor_after_shield = 0.0f;
        for (int i = 0; i < 60 * 80 && !shield_depleted; i++) {
            owner.update(kStep);
            if (target.health().shield <= 0.0f) {
                shield_depleted = true;
                armor_after_shield = target.health().armor;
            }
        }
        check(shield_depleted && armor_after_shield > 0.0f,
              "capital railgun shots deplete a stationary corvette shield");
        for (int i = 0; i < 60 * 20; i++) {
            owner.update(kStep);
        }
        check(target.health().armor < armor_after_shield,
              "capital railgun shots hit the stationary hull after the shield drops");
    }

    {
        ship owner(renderer, *owner_cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship target(renderer, *target_cls, { 0.0f, 0.0f, -1000.0f }, 0.0f);
        check(owner.install_weapon(large_slot, *railgun),
              "capital railgun fits for the lead check");
        target.order_fly_to({ 4000.0f, 0.0f, -1000.0f });
        owner.aim_at(target);
        const float shield_start = target.health().shield;
        const float armor_start = target.health().armor;
        float max_speed_seen = 0.0f;
        for (int i = 0; i < 60 * 30; i++) {
            target.update(kStep);
            owner.update(kStep);
            max_speed_seen = fmaxf(
                max_speed_seen, Vector3Length(target.velocity()));
        }
        check(max_speed_seen > 20.0f,
              "target corvette reaches cruising speed for the lead check");
        check(target.health().shield < shield_start
                  || target.health().armor < armor_start,
              "capital railgun leads a moving corvette and lands hits");
    }
}

void test_picket_respawn(null_renderer& renderer) {
    const grid_def& def = grid_def_for(scene_id::cygnus_picket);
    check(def.ships.size() == 1
              && def.ships[0].respawn_seconds == 60.0f,
          "cygnus picket corvette respawns after 60 seconds");
    grid_scene scene(lighting_system::instance(), def);
    scene.build(renderer);
    ship* hostile = nullptr;
    for (ship* unit : scene.ships()) {
        if (unit && unit->relation() == ship_relation::hostile) {
            hostile = unit;
            break;
        }
    }
    check(hostile != nullptr, "picket scene builds its hostile corvette");
    if (!hostile) {
        return;
    }
    hostile->take_damage(1000000.0f);
    scene.update(kStep);
    check(hostile->destroyed(),
          "picket corvette is destroyed for the respawn test");
    for (int i = 0; i < 58 * 60; i++) {
        scene.update(kStep);
    }
    check(hostile->destroyed(),
          "picket corvette stays destroyed before 60 seconds pass");
    for (int i = 0; i < 3 * 60; i++) {
        scene.update(kStep);
    }
    check(!hostile->destroyed()
              && hostile->health().shield == hostile->max_health().shield
              && hostile->health().armor == hostile->max_health().armor
              && hostile->health().structure
                  == hostile->max_health().structure,
          "picket corvette respawns with full durability after 60 seconds");
}

void test_ship_ai_movement(null_renderer& renderer) {
    const grid_def& def = grid_def_for(scene_id::cygnus_picket);
    grid_scene scene(lighting_system::instance(), def);
    scene.build(renderer);
    ship* hostile = nullptr;
    for (ship* unit : scene.ships()) {
        if (unit && unit->relation() == ship_relation::hostile) {
            hostile = unit;
            break;
        }
    }
    ship* player = scene.player();
    check(hostile != nullptr && player != nullptr,
          "picket scene builds its hostile and player for AI tests");
    if (!hostile || !player) {
        return;
    }
    const Vector3 start = hostile->position();
    scene.update(kStep);
    check(hostile->navigation_mode() == nav_mode::orbit,
          "picket AI orders an orbit around its target");
    for (int i = 0; i < 5 * 60; i++) {
        scene.update(kStep);
    }
    check(Vector3Distance(hostile->position(), start) > 100.0f,
          "picket moves through the shared navigation system");
    check(scene.ai_debug_text(hostile).find("AI:") != std::string::npos,
          "grid scene reports AI debug text for ships");

    const grid_def& fleet = grid_def_for(scene_id::fleet);
    bool found_titan = false;
    bool found_incoming = false;
    for (const grid_ship_spec& spec : fleet.ships) {
        if (spec.ship_class
            && TextIsEqual(spec.ship_class, "titan_blockout")) {
            found_titan = true;
            check(spec.ai_behavior == ship_ai_behavior::keep_range,
                  "fleet titan keeps range instead of orbiting");
        }
        if (spec.warp_in) {
            found_incoming = true;
            check(spec.auto_engage,
                  "warp-in ship engages through the same AI after arrival");
        }
    }
    check(found_titan && found_incoming,
          "fleet scene defines the titan and warp-in AI cases");
}

void test_reputation_kill_credit(const ship_class_def& cls,
                                 null_renderer& renderer) {
    const drone_def* light = find_drone("light_drone");
    check(light != nullptr,
          "light drone definition is available for kill credit tests");
    if (!light) {
        return;
    }
    const ship_durability full {
        light->shield, light->armor, light->structure
    };

    ship player(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship hostile(renderer, cls, { 0.0f, 0.0f, -100.0f }, 0.0f);
    ship friendly(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
    hostile.set_faction(faction_id::marauders);
    friendly.set_faction(faction_id::verge);

    {
        friendly.record_attacker(&hostile);
        reputation_state rep;
        reputation_state_init(rep);
        check(!reputation_on_player_kill(rep, friendly.faction(),
                                         friendly.recent_attacker(), &player)
                  && reputation_standing(rep, faction_id::verge) == 0
                  && reputation_standing(rep, faction_id::marauders) == 0
                  && reputation_standing(rep, faction_id::cygnus) == 0,
              "hostile NPC killing a friendly NPC leaves player standing unchanged");
    }

    {
        friendly.record_attacker(&player);
        reputation_state rep;
        reputation_state_init(rep);
        check(reputation_on_player_kill(rep, friendly.faction(),
                                        friendly.recent_attacker(), &player)
                  && reputation_standing(rep, faction_id::verge) == -5
                  && reputation_standing(rep, faction_id::marauders) == 1,
              "player killing a friendly ship still costs that faction standing");
    }

    {
        hostile.record_attacker(&player);
        reputation_state rep;
        reputation_state_init(rep);
        check(reputation_on_player_kill(rep, hostile.faction(),
                                        hostile.recent_attacker(), &player)
                  && reputation_standing(rep, faction_id::marauders) == -5
                  && reputation_standing(rep, faction_id::verge) == 1
                  && reputation_standing(rep, faction_id::cygnus) == 1,
              "player killing a hostile ship still earns standings");
    }

    {
        drone attacker(renderer, *light, player, { 0.0f, 0.0f, -60.0f }, 0.0f,
                       full, 1.0f, 1.0f, 1.0f, 0.0f);
        hostile.record_attacker(&attacker);
        reputation_state rep;
        reputation_state_init(rep);
        check(reputation_on_player_kill(rep, hostile.faction(),
                                        hostile.recent_attacker(), &player)
                  && reputation_standing(rep, faction_id::marauders) == -5,
              "kill by the player's drone is credited to the player");
    }

    {
        drone other_drone(renderer, *light, hostile, { 0.0f, 0.0f, -80.0f },
                          0.0f, full, 1.0f, 1.0f, 1.0f, 0.0f);
        friendly.record_attacker(&other_drone);
        reputation_state rep;
        reputation_state_init(rep);
        check(!reputation_on_player_kill(rep, friendly.faction(),
                                         friendly.recent_attacker(), &player)
                  && reputation_standing(rep, faction_id::verge) == 0,
              "kill by another ship's drone is not credited to the player");
    }

    {
        reputation_state rep;
        reputation_state_init(rep);
        check(!reputation_on_player_kill(rep, friendly.faction(), nullptr,
                                         &player)
                  && reputation_standing(rep, faction_id::verge) == 0,
              "kill with no recent attacker is not credited to the player");
    }
}

void test_dev_spawn_ship(null_renderer& renderer) {
    grid_def def;
    def.id = scene_id::fleet;
    def.ship_class = "corvette_glb";
    def.player_weapons = { "pulse_laser_s" };
    grid_scene scene(lighting_system::instance(), def);
    scene.build(renderer);
    reputation_state rep;
    reputation_state_init(rep);

    grid_ship_spec friendly;
    friendly.ship_class = "corvette_glb";
    friendly.weapons = { "pulse_laser_s" };
    friendly.relation = ship_relation::friendly;
    friendly.faction = faction_id::verge;
    friendly.auto_engage = true;
    friendly.position = { 0.0f, 0.0f, -300.0f };
    ship* added_friendly = scene.spawn_ship(friendly);
    check(added_friendly != nullptr && scene.ships().size() == 1
              && added_friendly->relation() == ship_relation::friendly,
          "runtime ship spawn adds a non-player ship");

    grid_ship_spec hostile = friendly;
    hostile.relation = ship_relation::hostile;
    hostile.faction = faction_id::marauders;
    hostile.aim_at_player = true;
    hostile.position = { 0.0f, 0.0f, -400.0f };
    ship* added_hostile = scene.spawn_ship(hostile);
    scene.apply_reputation(rep);
    bool has_friendly = false;
    bool has_hostile = false;
    for (ship* unit : scene.friendlies()) {
        has_friendly = has_friendly || unit == added_friendly;
    }
    for (ship* unit : scene.hostiles()) {
        has_hostile = has_hostile || unit == added_hostile;
    }
    check(added_hostile != nullptr && has_friendly && has_hostile,
          "spawned ships enter the friendly and hostile lists");
    scene.update(kStep);
    check(added_hostile && added_hostile->current_target() == scene.player(),
          "spawned hostile engages the player through the normal AI path");

    added_hostile->take_damage(1000000.0f);
    scene.update(kStep);
    check(added_hostile->destroyed(),
          "runtime spawned ship can be destroyed without disturbing respawn");
}

void run_combat_tests() {
    test_weapon_catalog_contracts();
    test_shield_bubble_lifecycle();
    const ship_class_def* cls = find_ship_class("corvette_glb");
    check(cls != nullptr, "combat tests find the corvette class");
    if (!cls) {
        return;
    }
    null_renderer renderer;
    test_lock_timing_by_ship_state();
    test_wreck_behavior(*cls, renderer);
    test_damage_and_repair(*cls, renderer);
    test_shield_geometry(*cls, renderer);
    test_weapon_fitting_and_gating(*cls, renderer);
    test_projectile_weapon(*cls, renderer);
    test_projectile_retains_launch_target(*cls, renderer);
    test_projectile_aim_and_lead(renderer);
    test_capacitor_gating(*cls, renderer);
    test_repair_modules(*cls, renderer);
    test_overload_burnout(*cls, renderer);
    test_locks_yaw_and_align(*cls, renderer);
    test_combat_feed(*cls, renderer);
    test_self_destruction_cleanup(*cls, renderer);
    test_turret_arc_and_online_gating(*cls, renderer);
    test_mining_lasers_and_asteroids(*cls, renderer);
    test_drone_combat(*cls, renderer);
    test_reputation_kill_credit(*cls, renderer);
    test_mining_drones(*cls, renderer);
    test_picket_respawn(renderer);
    test_dev_spawn_ship(renderer);
    test_ship_ai_movement(renderer);
    test_model_mesh_picking(renderer);
}
