#include "object/relic_container.hpp"

#include <raymath.h>

#include "object/model_object.hpp"

relic_container::relic_container(mesh_renderer& renderer,
                                 const char* model_path, float model_length,
                                 const Vector3& position, float yaw_deg,
                                 const char* name,
                                 std::vector<cargo_entry> loot, Color tint)
    : name_(name ? name : "CONTAINER")
    , position_(position)
    , yaw_deg_(yaw_deg)
    , length_(model_length)
    , loot_(std::move(loot)) {
    if (model_path && model_path[0] != '\0' && model_length > 0.0f) {
        model_ = std::make_unique<model_object>(
            renderer, model_path, model_length, position, yaw_deg, tint);
    }
}

relic_container::~relic_container() = default;

void relic_container::draw(const camera_3d& cam, int window_height) const {
    if (looted_ || !model_) {
        return;
    }
    model_->draw(cam, window_height);
}

void relic_container::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
    if (model_) {
        model_->set_pose(position_, yaw_deg_);
    }
}

void relic_container::set_preview_scale(float scale) {
    if (model_) {
        model_->set_preview_scale(scale);
    }
}

bool relic_container::blocks_line(const Vector3& from,
                                  const Vector3& to) const {
    if (looted_ || !model_) {
        return false;
    }
    return model_->blocks_line(from, to);
}

std::vector<cargo_entry> relic_container::take_loot() {
    looted_ = true;
    std::vector<cargo_entry> out = std::move(loot_);
    loot_.clear();
    return out;
}
