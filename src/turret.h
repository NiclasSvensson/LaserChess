#ifndef TURRET
#define TURRET

#include "tile.h"

class Turret : public Tile {
    private:
        const sf::Texture* broken_texture;
        sf::Color beam_color;
        float degrees;      // 0 = pointing up, clockwise
        bool broken;

    public:
        Turret(const sf::Texture &texture, const sf::Texture &broken_texture,
               sf::Color beam_color, sf::Vector2f center, float scale, float degrees);
        sf::Color GetBeamColor() const;
        bool IsBroken() const;
        void Break();
        void Update(float seconds, sf::Vector2f mouse);
};

#endif
