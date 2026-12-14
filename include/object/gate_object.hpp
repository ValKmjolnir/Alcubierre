#pragma once

#include <raylib.h>
#include <raymath.h>

#include <memory>

#include "object/object.hpp"

class mesh_renderer;
class model_object;

class gate_object: public object {
public:
    gate_object(mesh_renderer& renderer, const Vector3& position,
                float yaw_deg = 0.0f, const char* model_path = nullptr,
                float model_length = 0.0f);
    ~gate_object() override;

    gate_object(const gate_object&) = delete;
    gate_object& operator=(const gate_object&) = delete;

    void draw(const camera_3d& camera, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

private:
    mesh_renderer* renderer_;
    Vector3 position_;
    float yaw_deg_;
    float preview_scale_ = 1.0f;

    std::unique_ptr<model_object> model_;

    const Mesh* ring_;
    const Mesh* inner_ring_;
    const Mesh* pylon_;
};
