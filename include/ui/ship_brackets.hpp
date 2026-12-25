#pragma once

#include <raylib.h>

#include <vector>

class camera_3d;
class ship;
class wreck;
class relic_container;
class targetable;
struct asteroid_rock;

class ship_brackets {
public:
    void draw(const camera_3d& camera, int width, int height,
              const std::vector<ship*>& ships,
              const std::vector<asteroid_rock*>& asteroids,
              const std::vector<wreck*>& wrecks,
              const std::vector<relic_container*>& containers,
              const targetable* target, const ship* player) const;
    ship* pick(const camera_3d& camera, int width, int height,
               const std::vector<ship*>& ships, const ship* target,
               Vector2 point) const;
    asteroid_rock* pick_asteroid(
        const camera_3d& camera, int width, int height,
        const std::vector<asteroid_rock*>& asteroids,
        const targetable* target, Vector2 point) const;
    wreck* pick_wreck(
        const camera_3d& camera, int width, int height,
        const std::vector<wreck*>& wrecks,
        const targetable* target, Vector2 point) const;
    relic_container* pick_container(
        const camera_3d& camera, int width, int height,
        const std::vector<relic_container*>& containers,
        const targetable* target, Vector2 point) const;
};
