#ifndef TURRET
#define TURRET

#include "tile.h"

class Turret : public Tile {
    private:
        float degrees;      // 0 = pointing up, clockwise

    public:
        Turret(const sf::Texture &texture, sf::Vector2f center, float scale, float degrees);
        void Update(float seconds, sf::Vector2f mouse);
};

#endif
