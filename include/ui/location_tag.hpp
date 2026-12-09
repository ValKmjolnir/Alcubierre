#pragma once

// Top-left location readout: region, star system, and the current grid sector.
class location_tag {
public:
    void draw(const char* region, const char* system, const char* grid) const;

    // Screen-space extent of the readout, so panels can default to sitting
    // just below it instead of guessing pixel offsets.
    static int left();
    static int bottom();
};
