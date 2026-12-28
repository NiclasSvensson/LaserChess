#include "turret.h"

Turret::Turret(const sf::Texture &texture, sf::Vector2f center, float scale, float degrees)
    : Tile(texture, center, scale), degrees(degrees)
{
    Place(degrees, 0.0f);
}

void Turret::Update(float seconds, sf::Vector2f mouse) {
    UpdateHover(seconds, mouse);
    Place(degrees, 0.0f);
}
