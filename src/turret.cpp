#include "constants.h"
#include "turret.h"

Turret::Turret(const sf::Texture &texture, const sf::Texture &broken_texture,
               sf::Color beam_color, sf::Vector2f center, float scale, float degrees)
    : Tile(texture, center, scale), broken_texture(&broken_texture),
      beam_color(beam_color), degrees(degrees), broken(false)
{
    Place(degrees, 0.0f);
}

sf::Color Turret::GetBeamColor() const {
    return beam_color;
}

bool Turret::IsBroken() const {
    return broken;
}

void Turret::Break() {
    broken = true;
    SetTexture(*broken_texture);
}

void Turret::Update(float seconds, sf::Vector2f mouse) {
    // A broken turret can't be used, so it doesn't react to the mouse
    UpdateHover(seconds, broken ? MOUSE_NOWHERE : mouse);
    Place(degrees, 0.0f);
}
