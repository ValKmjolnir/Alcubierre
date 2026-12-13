#pragma once

class combat_feed;

// EVE-style combat message stack: centred along the top edge, oldest at the
// top and newest at the bottom, fading out before removal.
class combat_broadcast {
public:
    void draw(int window_width, int window_height, const combat_feed& feed) const;
};
