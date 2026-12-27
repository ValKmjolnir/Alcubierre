#pragma once

#include "ship/ship.hpp"

class warp_in_ship: public ship {
public:
    warp_in_ship(mesh_renderer& renderer, const ship_class_def& cls,
                 const Vector3& start, const Vector3& end, float yaw_deg);

    void update(float dt) override;
    void draw(const camera_3d& cam, int window_height) const override;
    ship_runtime_state runtime_state() const override;
    void write_runtime_state(ship_runtime_state& state) const override;
    void restore_runtime_state(const ship_runtime_state& state) override;
    bool warping() const override { return warping_; }

private:
    Vector3 start_ {};
    Vector3 end_ {};
    float elapsed_ = 0.0f;
    bool warping_ = true;
};
