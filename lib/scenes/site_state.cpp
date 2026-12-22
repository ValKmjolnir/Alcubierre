#include "scenes/site_state.hpp"

namespace {

size_t site_index(scene_id id) {
    return static_cast<size_t>(id);
}

}

site_state& site_state_store::for_site(scene_id id) {
    const size_t index = site_index(id);
    if (sites_.size() <= index) {
        sites_.resize(index + 1);
    }
    return sites_[index];
}

const site_state* site_state_store::find(scene_id id) const {
    const size_t index = site_index(id);
    if (index >= sites_.size()) {
        return nullptr;
    }
    return &sites_[index];
}
