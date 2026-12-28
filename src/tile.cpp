#include <algorithm>
#include "constants.h"
#include "tile.h"

const float HOVER_SECONDS = 0.08f;
const float HOVER_LIFT = 0.16f;             // How much bigger a hovered tile is
const int HOVER_BRIGHTNESS = 185;           // 255 = unchanged, lower = darker

Tile::Tile(const sf::Texture &texture, sf::Vector2f center, float scale)
    : sprite(texture), hover(0.0f), brightness(1.0f)
{
    const float size = TILE_ART_SIZE*scale;
    base_scale = size/texture.getSize().x;
    bound = {center - sf::Vector2f(size/2, size/2), {size, size}};

    sprite.setOrigin(sf::Vector2f(texture.getSize())/2.0f);
    sprite.setPosition(center);
    sprite.setScale({base_scale, base_scale});
}

// Takes effect on the next UpdateHover
void Tile::SetBrightness(float new_brightness) {
    brightness = new_brightness;
}

// The new texture must have the same size as the old one
void Tile::SetTexture(const sf::Texture &texture) {
    sprite.setTexture(texture);
}

void Tile::Place(float degrees, float lift) {
    const float scale = base_scale*(1.0f + HOVER_LIFT*hover + lift);
    sprite.setRotation(sf::degrees(degrees));
    sprite.setScale({scale, scale});
}

// Uses the resting size, so a growing tile never steals the mouse from another
bool Tile::Contains(sf::Vector2f point) const {
    return bound.contains(point);
}

float Tile::Height() const {
    return sprite.getScale().x/base_scale - 1.0f;
}

void Tile::UpdateHover(float seconds, sf::Vector2f mouse) {
    const float step = seconds/HOVER_SECONDS;
    hover = std::clamp(hover + (Contains(mouse) ? step : -step), 0.0f, 1.0f);

    const auto light = static_cast<std::uint8_t>((255 - (255 - HOVER_BRIGHTNESS)*hover)*brightness);
    sprite.setColor(sf::Color(light, light, light));
}

void Tile::Draw(sf::RenderTarget &target) const {
    // The shadow falls further away the higher the tile is
    if (Height() > 0.001f) {
        sf::RectangleShape shadow(bound.size*(1.0f + Height()/2));
        shadow.setOrigin(shadow.getSize()/2.0f);
        shadow.setPosition(sprite.getPosition() + bound.size*(Height()/2));
        shadow.setRotation(sprite.getRotation());
        shadow.setFillColor(sf::Color(0, 0, 0, 130));
        target.draw(shadow);
    }

    target.draw(sprite);
}
