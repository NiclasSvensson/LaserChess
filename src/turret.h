#ifndef TURRET
#define TURRET

#include "tile.h"

class Turret : public Tile {
    private:
        const sf::Texture* broken_texture;
        sf::Color beam_color;
        float degrees;      // 0 = pointing up, clockwise
        bool broken;
        float power;        // 0 = switched off, 1 = ready to be used

    public:
        Turret(const sf::Texture &texture, const sf::Texture &broken_texture,
               sf::Color beam_color, sf::Vector2f center, float scale, float degrees);
        sf::Color GetBeamColor() const;
        bool IsBroken() const;
        void Break();
        float GetPower() const;
        // Active turrets belong to the player whose turn it is
        void Update(float seconds, sf::Vector2f mouse, bool active);
};

#endif
