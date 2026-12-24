#include "object/wreck.hpp"

#include <raymath.h>

#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr Color kWreckTint { 92, 88, 86, 255 };

}

wreck::wreck(mesh_renderer& renderer, const ship_class_def& cls,
             const Vector3& position, float yaw_deg,
             std::vector<cargo_entry> cargo,
             std::vector<cargo_entry> salvage)
    : renderer_(&renderer)
    , class_id_(cls.id)
    , name_(std::string(cls.name) + " Wreck")
    , position_(position)
    , yaw_deg_(yaw_deg)
    , length_(cls.length)
    , cargo_(std::move(cargo))
    , salvage_(std::move(salvage)) {
    if (cls.model_path) {
        model_ = std::make_unique<model_object>(
            renderer, cls.model_path, cls.model_target_length,
            position, yaw_deg, kWreckTint);
    }
}

wreck::~wreck() = default;

void wreck::draw(const camera_3d& cam, int window_height) const {
    if (destroyed_ || !model_) {
        return;
    }
    model_->draw(cam, window_height);
}

void wreck::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
    if (model_) {
        model_->set_pose(position_, yaw_deg_);
    }
}

void wreck::set_preview_scale(float scale) {
    preview_scale_ = scale;
    if (model_) {
        model_->set_preview_scale(scale);
    }
}

bool wreck::blocks_line(const Vector3& from, const Vector3& to) const {
    if (destroyed_ || !model_) {
        return false;
    }
    return model_->blocks_line(from, to);
}

std::vector<cargo_entry> wreck::take_cargo() {
    std::vector<cargo_entry> out;
    out.swap(cargo_);
    return out;
}

std::vector<cargo_entry> wreck::take_salvage() {
    if (destroyed_) {
        return {};
    }
    std::vector<cargo_entry> out;
    out.swap(salvage_);
    cargo_.clear();
    destroyed_ = true;
    return out;
}
