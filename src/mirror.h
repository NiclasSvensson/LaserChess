#ifndef MIRROR
#define MIRROR

#include "tile.h"

class Mirror : public Tile {
    private:
        int turns;          // Finished quarter turns clockwise, 0-3
        int pending;        // Quarter turns left to animate
        float progress;     // 0-1 through the current quarter turn

    public:
        Mirror(const sf::Texture &texture, sf::Vector2f center, float scale);
        void Rotate();
        bool IsRotating() const;
        // Directions are one step on the board, for example {0, 1} is down
        bool LetsThrough(sf::Vector2i direction) const;
        sf::Vector2i Bounce(sf::Vector2i direction) const;
        void Update(float seconds, sf::Vector2f mouse);
};

#endif
