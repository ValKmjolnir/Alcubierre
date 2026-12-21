#include "combat/weapon_def.hpp"

namespace {

const weapon_def kWeapons[] = {
    // id, name, category, size, delivery, damage, range, cooldown,
    // turret scale, barrels, barrel length, barrel radius,
    // colour, beam width, pulse speed, projectile speed, radius, lifetime
    // Projectile lifetimes must stay >= range / projectile_speed, otherwise
    // the shot expires before reaching the listed range.
    { "pulse_laser_s", "Pulse Laser", weapon_category::offensive, weapon_size::small,
      weapon_delivery::beam, 16.0f, 1800.0f, 2.0f,
      0.26f, 2, 2.6f, 0.10f,
      Color { 255, 150, 100, 255 }, 0.06f, 4.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 5.0f },

    { "mining_laser_s", "Small Mining Laser", weapon_category::mining, weapon_size::small,
      weapon_delivery::beam, 0.0f, 1200.0f, 1.0f,
      0.30f, 2, 2.2f, 0.08f,
      Color { 110, 255, 205, 255 }, 0.05f, 4.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 2.0f, 4 },

    { "autocannon_s", "Autocannon", weapon_category::offensive, weapon_size::small,
      weapon_delivery::projectile, 10.0f, 1200.0f, 1.5f,
      0.24f, 3, 2.4f, 0.09f,
      Color { 255, 205, 120, 255 }, 0.0f, 0.0f, 220.0f, 0.05f, 5.70f },

    { "point_defence_s", "Point Defence", weapon_category::defensive, weapon_size::small,
      weapon_delivery::projectile, 1.0f, 600.0f, 0.10f,
      0.18f, 4, 2.0f, 0.07f,
      Color { 190, 220, 255, 255 }, 0.0f, 0.0f, 300.0f, 0.035f, 2.2f },

    { "shield_restorer_s", "Shield Restorer", weapon_category::support, weapon_size::small,
      weapon_delivery::utility, 0.0f, 1400.0f, 8.0f,
      0.26f, 0, 0.0f, 0.0f,
      Color { 110, 170, 255, 255 }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::shield, 60.0f, 45.0f },

    { "armor_repairer_s", "Armor Repairer", weapon_category::support, weapon_size::small,
      weapon_delivery::utility, 0.0f, 1400.0f, 9.0f,
      0.26f, 0, 0.0f, 0.0f,
      Color { 255, 190, 130, 255 }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::armor, 45.0f, 50.0f },

    { "supply_feeder_s", "Supply Feeder", weapon_category::support, weapon_size::small,
      weapon_delivery::utility, 0.0f, 800.0f, 10.0f,
      0.22f, 0, 0.0f, 0.0f,
      Color { 150, 255, 170, 255 }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },

    { "mining_laser_m", "Medium Mining Laser", weapon_category::mining, weapon_size::medium,
      weapon_delivery::beam, 0.0f, 1800.0f, 1.2f,
      0.60f, 2, 2.6f, 0.10f,
      Color { 110, 255, 205, 255 }, 0.08f, 4.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 5.0f, 8 },

    { "railgun_m", "Railgun", weapon_category::offensive, weapon_size::medium,
      weapon_delivery::projectile, 110.0f, 3200.0f, 2.4f,
      0.62f, 2, 3.6f, 0.13f,
      Color { 255, 170, 90, 255 }, 0.0f, 0.0f, 320.0f, 0.10f, 10.2f },

    { "flak_battery_m", "Flak Battery", weapon_category::defensive, weapon_size::medium,
      weapon_delivery::projectile, 6.0f, 1000.0f, 0.35f,
      0.55f, 4, 2.2f, 0.10f,
      Color { 255, 235, 180, 255 }, 0.0f, 0.0f, 240.0f, 0.05f, 4.4f },

    { "mining_laser_l", "Large Mining Laser", weapon_category::mining, weapon_size::large,
      weapon_delivery::beam, 0.0f, 2400.0f, 1.5f,
      2.6f, 4, 2.2f, 0.10f,
      Color { 110, 255, 205, 255 }, 0.14f, 4.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 12.0f, 16 },

    { "railgun_c", "Capital Railgun", weapon_category::offensive, weapon_size::large,
      weapon_delivery::projectile, 320.0f, 4800.0f, 3.6f,
      2.8f, 4, 3.2f, 0.11f,
      Color { 255, 170, 90, 255 }, 0.0f, 0.0f, 380.0f, 0.14f, 13.0f },

    { "mining_laser_c", "Capital Mining Laser", weapon_category::mining, weapon_size::capital,
      weapon_delivery::beam, 0.0f, 3600.0f, 2.0f,
      13.0f, 4, 1.8f, 0.07f,
      Color { 110, 255, 205, 255 }, 0.22f, 4.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 30.0f, 32 },

    { "beam_lance_c", "Beam Lance", weapon_category::offensive, weapon_size::capital,
      weapon_delivery::beam, 900.0f, 7200.0f, 6.4f,
      13.0f, 4, 1.8f, 0.07f,
      Color { 150, 200, 255, 255 }, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 120.0f },

    { "spinal_lance_c", "Spinal Lance", weapon_category::offensive, weapon_size::capital,
      weapon_delivery::beam, 2400.0f, 10400.0f, 18.0f,
      14.0f, 4, 2.0f, 0.09f,
      Color { 120, 230, 255, 255 }, 1.6f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::none, 0.0f, 400.0f },

    { "flak_battery_c", "Capital Flak Battery", weapon_category::defensive, weapon_size::large,
      weapon_delivery::projectile, 18.0f, 2800.0f, 0.30f,
      5.0f, 4, 2.2f, 0.08f,
      Color { 255, 225, 160, 255 }, 0.0f, 0.0f, 400.0f, 0.20f, 7.2f },

    { "point_defence_c", "Capital Point Defence", weapon_category::defensive, weapon_size::small,
      weapon_delivery::projectile, 4.0f, 1800.0f, 0.12f,
      2.2f, 4, 2.4f, 0.09f,
      Color { 200, 230, 255, 255 }, 0.0f, 0.0f, 500.0f, 0.08f, 3.8f },

    { "shield_restorer_c", "Capital Shield Restorer", weapon_category::support, weapon_size::large,
      weapon_delivery::utility, 0.0f, 6000.0f, 12.0f,
      6.0f, 0, 0.0f, 0.0f,
      Color { 110, 170, 255, 255 }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::shield, 600.0f, 400.0f },

    { "armor_repairer_c", "Capital Armor Repairer", weapon_category::support, weapon_size::large,
      weapon_delivery::utility, 0.0f, 6000.0f, 12.0f,
      6.0f, 0, 0.0f, 0.0f,
      Color { 255, 190, 130, 255 }, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
      repair_layer::armor, 450.0f, 450.0f },
};

constexpr int kWeaponCount = static_cast<int>(sizeof(kWeapons) / sizeof(kWeapons[0]));

} // namespace

int weapon_size_rank(weapon_size size) {
    switch (size) {
    case weapon_size::small: return 0;
    case weapon_size::medium: return 1;
    case weapon_size::large: return 2;
    case weapon_size::capital: return 3;
    }
    return 0;
}

bool weapon_fits(weapon_size slot, weapon_size weapon) {
    return slot == weapon;
}

const weapon_def* weapon_catalog() {
    return kWeapons;
}

int weapon_catalog_size() {
    return kWeaponCount;
}

const weapon_def* find_weapon(const char* id) {
    for (int i = 0; i < kWeaponCount; i++) {
        if (TextIsEqual(kWeapons[i].id, id)) {
            return &kWeapons[i];
        }
    }
    return nullptr;
}
