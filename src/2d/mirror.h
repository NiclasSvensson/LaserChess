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
        void Update(float seconds, sf::Vector2f mouse);
};

#endif
