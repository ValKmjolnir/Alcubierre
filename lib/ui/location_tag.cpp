#include "ui/location_tag.hpp"

#include <raylib.h>

#include <cstdio>

namespace {

constexpr int kX = 24;
constexpr int kY = 22;

constexpr int kRegionSize = 12;
constexpr int kSystemSize = 26;
constexpr int kSectorSize = 13;

constexpr int kSystemY = kY + 18;
constexpr int kSectorY = kY + 50;

const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kText { 232, 241, 250, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kShadow { 0, 0, 0, 150 };

void draw_shadowed(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x + 1, y + 1, size, kShadow);
    DrawText(text, x, y, size, color);
}

}

void location_tag::draw(const char* region, const char* system,
                        const char* grid) const {
    char sector[64];
    snprintf(sector, sizeof(sector), "%s GRID", grid ? grid : "");

    draw_shadowed(region, kX, kY, kRegionSize, kMuted);
    draw_shadowed(system, kX, kSystemY, kSystemSize, kText);
    draw_shadowed(sector, kX, kSectorY, kSectorSize, kAccent);
}

int location_tag::left() {
    return kX;
}

int location_tag::bottom() {
    return kSectorY + kSectorSize;
}
