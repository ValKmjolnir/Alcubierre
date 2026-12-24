#pragma once

#include <raylib.h>

#include <memory>
#include <string>
#include <vector>

#include "combat/targetable.hpp"
#include "object/object.hpp"
#include "ship/player_fleet.hpp"

class mesh_renderer;
class model_object;
struct ship_class_def;

// Left-behind hull of a destroyed ship. Cargo can be looted and the hull
// salvaged for salvage materials; salvage removes the wreck.
class wreck: public object, public targetable {
public:
    wreck(mesh_renderer& renderer, const ship_class_def& cls,
          const Vector3& position, float yaw_deg,
          std::vector<cargo_entry> cargo,
          std::vector<cargo_entry> salvage);
    ~wreck() override;

    wreck(const wreck&) = delete;
    wreck& operator=(const wreck&) = delete;

    void draw(const camera_3d& cam, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

    target_kind kind() const override { return target_kind::wreck; }
    bool destroyed() const override { return destroyed_; }
    Vector3 aim_point() const override { return position_; }
    const char* target_name() const override { return name_.c_str(); }
    const char* target_type() const override { return "WRECK"; }
    float marker_length() const override { return length_; }
    ship_relation relation() const override { return ship_relation::neutral; }

    const char* class_id() const { return class_id_.c_str(); }
    Vector3 position() const { return position_; }
    float yaw_deg() const { return yaw_deg_; }
    const std::vector<cargo_entry>& cargo() const { return cargo_; }
    const std::vector<cargo_entry>& salvage_items() const { return salvage_; }
    bool has_cargo() const { return !cargo_.empty(); }
    std::vector<cargo_entry> take_cargo();
    std::vector<cargo_entry> take_salvage();

private:
    mesh_renderer* renderer_;
    std::unique_ptr<model_object> model_;
    std::string class_id_;
    std::string name_;
    Vector3 position_;
    float yaw_deg_;
    float length_;
    float preview_scale_ = 1.0f;
    std::vector<cargo_entry> cargo_;
    std::vector<cargo_entry> salvage_;
    bool destroyed_ = false;
};

struct wreck_state {
    std::string class_id;
    Vector3 position {};
    float yaw_deg = 0.0f;
    std::vector<cargo_entry> cargo;
    std::vector<cargo_entry> salvage;
};
