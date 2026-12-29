#include <raylib.h>
#include <raymath.h>

#include "test_check.hpp"
#include "test_suites.hpp"

#include "combat/combat_feed.hpp"
#include "combat/target_lock.hpp"
#include "combat/weapon_def.hpp"
#include "combat/weapon_mount.hpp"
#include "object/effect_visuals.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "skills/skill.hpp"
#include "utils/shader_manager.hpp"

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

void test_target_lock() {
    target_lock lock;
    lock.reset();
    lock.set_duration(4.0f);
    lock.update(2.0f);
    check_near(lock.progress(), 0.5f, 0.01f,
               "target_lock reports half progress at half its duration");
    check(!lock.locked(), "target_lock stays open before its duration");

    lock.update(1.9f);
    check(!lock.locked(), "target_lock stays open just under its duration");
    lock.update(0.2f);
    check(lock.locked(), "target_lock completes at its duration");
    check(lock.progress() == 1.0f, "locked target reports full progress");

    target_lock clamped;
    clamped.set_duration(0.1f);
    check_near(clamped.duration(), target_lock::kMinAcquireSeconds, 0.01f,
               "target lock duration clamps to the minimum");
    clamped.set_duration(99.0f);
    check_near(clamped.duration(), target_lock::kMaxAcquireSeconds, 0.01f,
               "target lock duration clamps to the maximum");
}

void test_navigation(const ship_class_def& cls, null_renderer& renderer) {
    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const Vector3 goal { 100.0f, 0.0f, 0.0f };
        unit.order_fly_to(goal);
        run_steps(unit, 600);
        const float distance = Vector3Distance(unit.position(), goal);
        check(distance < 5.0f, "fly_to stops on the target point");
        check(Vector3Length(unit.velocity()) < 0.5f, "fly_to settles at rest");
    }

    {
        ship target(renderer, cls, { 100.0f, 0.0f, 0.0f }, 0.0f);
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.order_approach(target);
        for (int i = 0; i < 600; i++) {
            unit.update(kStep);
            target.update(kStep);
        }
        const float distance = Vector3Distance(unit.position(), target.aim_point());
        check(distance > 13.0f && distance < 18.0f,
              "approach settles at the hull-sum stop distance");
    }

    {
        ship target(renderer, cls, { 100.0f, 0.0f, 0.0f }, 0.0f);
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.order_orbit(target);
        for (int i = 0; i < 900; i++) {
            unit.update(kStep);
            target.update(kStep);
        }
        const float distance = Vector3Distance(unit.position(), target.aim_point());
        check(distance > 28.0f && distance < 50.0f,
              "orbit settles near the 2.5x hull-length radius");
    }

    {
        ship target(renderer, cls, { 100.0f, 0.0f, 0.0f }, 0.0f);
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.order_keep_at_range(target);
        for (int i = 0; i < 600; i++) {
            unit.update(kStep);
            target.update(kStep);
        }
        const float distance = Vector3Distance(unit.position(), target.aim_point());
        check(distance > 21.0f && distance < 24.0f,
              "keep_range holds the 1.5x hull-length radius");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.order_fly_to({ 100.0f, 0.0f, 0.0f });
        run_steps(unit, 180);
        unit.order_stop();
        run_steps(unit, 120);
        check(Vector3Length(unit.velocity()) < 0.1f,
              "order_stop brings the ship to rest");
    }
}

void test_repair_cooldown_persists(const ship_class_def& cls,
                                   null_renderer& renderer) {
    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    const weapon_def* restorer = find_weapon("shield_restorer_s");
    check(restorer != nullptr, "shield restorer is in the weapon catalog");
    if (!restorer) {
        return;
    }
    check(owner.install_weapon(0, *restorer)
              && owner.install_weapon(1, *restorer),
          "two shield restorers fit the corvette");
    weapon_mount* first = owner.mount_at(0);
    weapon_mount* second = owner.mount_at(1);
    if (!first || !second) {
        return;
    }

    const float max_shield = owner.max_health().shield;
    owner.take_damage(100.0f);
    owner.update(kStep);
    check_near(owner.health().shield, max_shield, 0.01f,
               "two shield restorers top off the shield");
    check(first->cycle_progress() < 0.5f
              && second->cycle_progress() < 0.5f,
          "shield restorers enter cooldown after a combined over-heal");

    owner.update(kStep);
    owner.update(kStep);
    check(first->cycle_progress() < 0.5f
              && second->cycle_progress() < 0.5f,
          "shield restorer cooldown keeps running while the shield is full");

    owner.take_damage(100.0f);
    const float damaged = owner.health().shield;
    owner.update(kStep);
    check_near(owner.health().shield, damaged, 0.01f,
               "shield restorers stay on cooldown for follow-up damage");
}

void test_capacitor(const ship_class_def& cls, null_renderer& renderer) {
    ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    const float full = unit.capacitor_max();
    check(unit.consume_capacitor(100.0f), "capacitor accepts an affordable draw");
    check_near(unit.capacitor(), full - 100.0f, 0.01f,
               "capacitor is reduced by the drawn amount");
    check(!unit.consume_capacitor(full), "capacitor rejects an unaffordable draw");
    check_near(unit.capacitor(), full - 100.0f, 0.01f,
               "rejected draw leaves the capacitor unchanged");

    run_steps(unit, 600);
    check_near(unit.capacitor(), full, 0.01f,
               "capacitor recharges to its maximum");
}

void test_weapon_cycle(const ship_class_def& cls, null_renderer& renderer) {
    ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);

    const weapon_def* laser = find_weapon("pulse_laser_s");
    check(laser != nullptr, "pulse laser is in the weapon catalog");
    if (!laser) {
        return;
    }
    check(owner.install_weapon(0, *laser), "pulse laser fits the first hardpoint");

    weapon_mount* mount = owner.mount_at(0);
    check(mount != nullptr, "mounted weapon is reachable");
    if (!mount) {
        return;
    }
    mount->toggle_overload();

    owner.aim_at(target);
    const float max_shield = target.max_health().shield;
    for (int i = 0; i < 480; i++) {
        owner.update(kStep);
        target.update(kStep);
    }

    check(owner.is_locked(&target), "outbound lock completes in flight");
    check(mount->cycling(), "mount reports an active cycle while engaged");
    check(target.health().shield < max_shield, "beam fire damages the target");
    check(mount->heat() > 0.02f, "overload accumulates heat per cycle");

    ship killer(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    ship victim(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
    const ship_durability victim_max = victim.max_health();
    victim.take_damage(victim_max.shield + victim_max.armor
                       + victim_max.structure - 1.0f);
    check(killer.install_weapon(0, *laser),
          "pulse laser installs for lethal-first-shot cooldown check");
    weapon_mount* lethal = killer.mount_at(0);
    if (lethal) {
        killer.aim_at(victim);
        for (int i = 0; i < 300 && !victim.destroyed(); i++) {
            killer.update(kStep);
            victim.update(kStep);
        }
        check(victim.destroyed(),
              "first beam pulse destroys the weakened target");
        run_steps(killer, 2);
        check(lethal->cycle_progress() < 0.5f,
              "beam enters cooldown after a lethal first pulse");
    }
}

void test_player_loadout(const ship_class_def& cls, null_renderer& renderer) {
    ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
    unit.apply_loadout({
        "pulse_laser_s", "", "bogus_weapon", "railgun_m", "shield_restorer_s"
    });
    check(unit.mount_at(0) != nullptr
              && TextIsEqual(unit.mount_at(0)->def().id, "pulse_laser_s"),
          "apply_loadout fits a valid weapon in its slot");
    check(unit.mount_at(1) == nullptr,
          "apply_loadout leaves empty slots unfitted");
    check(unit.mount_at(2) == nullptr,
          "apply_loadout skips unknown weapon ids");
    check(unit.mount_at(3) == nullptr,
          "apply_loadout rejects a weapon too large for the slot");
    check(unit.mount_at(4) != nullptr
              && TextIsEqual(unit.mount_at(4)->def().id, "shield_restorer_s"),
          "apply_loadout fits another weapon later in the list");

    unit.apply_loadout({ "autocannon_s" });
    check(unit.mount_at(0) != nullptr
              && TextIsEqual(unit.mount_at(0)->def().id, "autocannon_s"),
          "apply_loadout replaces the previous mounting");
    check(unit.mount_at(4) == nullptr,
          "apply_loadout clears slots omitted by the new loadout");

    unit.apply_loadout({});
    check(unit.mount_at(0) == nullptr,
          "empty apply_loadout removes every weapon");
}

void test_damage_roll() {
    SetRandomSeed(12345);
    bool all_in_range = true;
    bool saw_wrecking = false;
    bool saw_normal = false;
    for (int i = 0; i < 5000; i++) {
        const combat_damage_roll roll = roll_combat_damage(100.0f);
        if (roll.damage < 49.9f || roll.damage > 300.1f) {
            all_in_range = false;
        }
        if (roll.damage > 160.0f) {
            saw_wrecking = true;
        }
        if (roll.damage <= 150.0f) {
            saw_normal = true;
        }
    }
    check(all_in_range, "damage rolls stay inside 0.5x..3x");
    check(saw_normal, "damage rolls produce ordinary hits");
    check(saw_wrecking, "damage rolls occasionally produce wrecking blows");
}

void test_skill_bonuses_on_ship(const ship_class_def& cls,
                                null_renderer& renderer) {
    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        const float base_max = unit.capacitor_max();
        skill_bonuses bonuses;
        bonuses.capacitor_capacity_mult = 1.25f;
        bonuses.capacitor_recharge_mult = 2.0f;
        unit.set_skill_bonuses(bonuses);
        check_near(unit.capacitor_max(), base_max * 1.25f, 0.01f,
                   "capacitor management scales capacitor capacity");
        check_near(unit.capacitor(), base_max * 1.25f, 0.01f,
                   "capacity bonus keeps a full capacitor full");
        unit.consume_capacitor(unit.capacitor_max() * 0.5f);
        for (int i = 0; i < 60; i++) {
            unit.update(kStep);
        }
        check(unit.capacitor() > base_max * 1.25f * 0.5f,
              "capacitor systems operation speeds capacitor recharge");
    }

    {
        ship unit(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        skill_bonuses bonuses;
        bonuses.max_speed_mult = 1.25f;
        unit.set_skill_bonuses(bonuses);
        unit.order_fly_to({ 100000.0f, 0.0f, 0.0f });
        run_steps(unit, 600);
        check_near(Vector3Length(unit.velocity()), cls.max_speed * 1.25f,
                   0.5f, "navigation skill scales sub-warp max speed");
    }

    {
        ship base(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship base_target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
        base.aim_at(base_target);
        run_steps(base, 90);
        check(!base.is_locked(&base_target),
              "base lock is still acquiring after 1.5 s");

        ship skilled(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
        ship skilled_target(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
        skill_bonuses bonuses;
        bonuses.lock_time_mult = 0.5f;
        skilled.set_skill_bonuses(bonuses);
        skilled.aim_at(skilled_target);
        run_steps(skilled, 90);
        check(skilled.is_locked(&skilled_target),
              "targeting skill halves target lock acquisition time");
    }

    {
        const weapon_def* laser = find_weapon("pulse_laser_s");
        check(laser != nullptr, "pulse laser exists for gunnery test");
        if (laser) {
            auto run_damage = [&](float damage_mult) {
                SetRandomSeed(4242);
                ship owner(renderer, cls, { 0.0f, 0.0f, 0.0f }, 0.0f);
                skill_bonuses bonuses;
                bonuses.weapon_damage_mult = damage_mult;
                owner.set_skill_bonuses(bonuses);
                ship victim(renderer, cls, { 0.0f, 0.0f, -200.0f }, 0.0f);
                owner.install_weapon(0, *laser);
                owner.aim_at(victim);
                for (int i = 0; i < 360; i++) {
                    owner.update(kStep);
                    victim.update(kStep);
                }
                return cls.durability.shield - victim.health().shield;
            };
            const float base_damage = run_damage(1.0f);
            const float boosted_damage = run_damage(2.0f);
            check(base_damage > 0.0f
                      && boosted_damage > base_damage * 1.5f,
                  "gunnery skill scales weapon damage");
        }
    }
}

}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 180, "alcubierre tests");

    null_renderer renderer;
    const ship_class_def* cls = find_ship_class("corvette_glb");
    check(cls != nullptr, "corvette class is in the catalog");

    test_target_lock();
    test_damage_roll();
    if (cls) {
        test_navigation(*cls, renderer);
        test_capacitor(*cls, renderer);
        test_weapon_cycle(*cls, renderer);
        test_repair_cooldown_persists(*cls, renderer);
        test_player_loadout(*cls, renderer);
        test_skill_bonuses_on_ship(*cls, renderer);
    }
    run_scene_tests();
    run_warp_tests();
    run_combat_tests();
    run_ui_tests();
    run_core_tests();

    effect_visuals::unload();
    shader_manager::instance().unload_all();
    CloseWindow();

    return test_summary();
}
