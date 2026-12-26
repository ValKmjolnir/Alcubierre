#pragma once

#include <vector>

#include "object/asteroid_field.hpp"
#include "object/wreck.hpp"
#include "scenes/scene_id.hpp"
#include "ship/ship_class.hpp"

// Mutable per-site state kept across leaving and re-entering a site.
struct site_state {
    std::vector<asteroid_field_state> asteroid_fields;
    std::vector<ship_runtime_state> ships;
    std::vector<wreck_state> wrecks;
    std::vector<bool> containers_looted;
};

class site_state_store {
public:
    site_state& for_site(scene_id id);
    const site_state* find(scene_id id) const;
    const std::vector<site_state>& sites() const { return sites_; }
    void replace_sites(std::vector<site_state> sites) {
        sites_ = std::move(sites);
    }
    // Advances respawn timers for sites that are not currently loaded.
    void tick_asteroid_respawns(scene_id active, float dt);

private:
    std::vector<site_state> sites_;
};
