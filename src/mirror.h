#ifndef MIRROR
#define MIRROR

#include "tile.h"

class Mirror : public Tile {
    private:
        int turns;          // Finished quarter turns clockwise, 0-3
        int pending;        // Quarter turns left to animate
        float progress;     // 0-1 through the current quarter turn

    public:
        // Starts after the given number of quarter turns clockwise (0-3)
        Mirror(const sf::Texture &texture, sf::Vector2f center, float scale, int turns);
        void Rotate();
        bool IsRotating() const;
        // The side with the arrows, as one step on the board: {1, 0} is right.
        // A laser along the tunnel goes straight through, and a laser from
        // either of the other two sides is sent out through the exit.
        sf::Vector2i GetExit() const;
        bool LetsThrough(sf::Vector2i direction) const;
        void Update(float seconds, sf::Vector2f mouse);
};

#endif
