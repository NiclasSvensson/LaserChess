#include <algorithm>
#include "constants.h"
#include "turret.h"

const float POWER_SECONDS = 0.4f;
const float POWER_OFF_BRIGHTNESS = 0.45f;

Turret::Turret(const sf::Texture &texture, const sf::Texture &broken_texture,
               sf::Color beam_color, sf::Vector2f center, float scale, float degrees)
    : Tile(texture, center, scale), broken_texture(&broken_texture),
      beam_color(beam_color), degrees(degrees), broken(false), power(0.0f)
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

float Turret::GetPower() const {
    return power;
}

void Turret::Update(float seconds, sf::Vector2f mouse, bool active) {
    const float step = seconds/POWER_SECONDS;
    power = std::clamp(power + (active && !broken ? step : -step), 0.0f, 1.0f);
    SetBrightness(broken ? 1.0f : POWER_OFF_BRIGHTNESS + (1 - POWER_OFF_BRIGHTNESS)*power);

    // Only turrets that can be used right now react to the mouse
    UpdateHover(seconds, active && !broken ? mouse : MOUSE_NOWHERE);
    Place(degrees, 0.0f);
}
