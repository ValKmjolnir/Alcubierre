#pragma once

#include <raylib.h>
#include <raymath.h>

#include <memory>

#include "object/object.hpp"

class mesh_renderer;
class camera_3d;
class model_object;

class station_object: public object {
public:
    station_object(mesh_renderer& renderer, const Vector3& position,
                   float yaw_deg = 0.0f, const char* model_path = nullptr,
                   float model_length = 0.0f);
    ~station_object() override;

    station_object(const station_object&) = delete;
    station_object& operator=(const station_object&) = delete;

    void draw(const camera_3d& camera, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;
    bool hits_mesh(const Vector3& from, const Vector3& to) const;

    // World-space pose of the forward docking harbour, inside its collar.
    bool dock_exit_pose(Vector3& out_position, Vector3& out_forward) const;
    // World-space pose of the open capital berth alongside the outer spine.
    bool capital_berth_pose(Vector3& out_position, Vector3& out_forward) const;

private:
    mesh_renderer* renderer_;
    Vector3 position_;
    float yaw_deg_;
    float preview_scale_ = 1.0f;

    std::unique_ptr<model_object> model_;

    const Mesh* ring_;
    const Mesh* core_;
    const Mesh* arm_x_;
    const Mesh* arm_z_;
    const Mesh* module_;
};
