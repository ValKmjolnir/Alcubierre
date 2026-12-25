#pragma once

#include <raylib.h>

#include "ship/ship_relation.hpp"

enum class target_kind {
    ship,
    asteroid,
    wreck,
    container,
    drone
};

class targetable {
public:
    virtual ~targetable() = default;

    virtual target_kind kind() const = 0;
    virtual bool destroyed() const = 0;
    virtual Vector3 aim_point() const = 0;
    virtual bool blocks_line(const Vector3& from, const Vector3& to) const = 0;
    virtual const char* target_name() const = 0;
    virtual const char* target_type() const = 0;
    virtual float marker_length() const = 0;
    virtual float lock_signature_radius() const {
        const float length = marker_length();
        return length > 1.0f ? length : 1.0f;
    }
    virtual ship_relation relation() const = 0;
};
