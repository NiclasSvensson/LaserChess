#include <cmath>
#include "constants.h"
#include "mirror.h"

const float TURN_SECONDS = 0.3f;
const float LIFT = 0.25f;       // How much bigger the mirror is at the top of the lift
const float PI = 3.14159265f;

Mirror::Mirror(const sf::Texture &texture, sf::Vector2f center, float scale)
    : sprite(texture), turns(0), pending(0), progress(0.0f)
{
    const float size = TILE_ART_SIZE*scale;
    base_scale = size/texture.getSize().x;
    bound = {center - sf::Vector2f(size/2, size/2), {size, size}};

    sprite.setOrigin(sf::Vector2f(texture.getSize())/2.0f);
    sprite.setPosition(center);
    sprite.setScale({base_scale, base_scale});
}

bool Mirror::Contains(sf::Vector2f point) const {
    return bound.contains(point);
}

void Mirror::Rotate() {
    pending++;
}

bool Mirror::IsRotating() const {
    return pending > 0;
}

void Mirror::Update(float seconds) {
    if (!IsRotating())
        return;

    progress += seconds/TURN_SECONDS;
    while (progress >= 1.0f && pending > 0) {
        progress -= 1.0f;
        pending--;
        turns = (turns + 1) % 4;
    }
    if (pending == 0)
        progress = 0.0f;

    // Slow start and stop, and closest to the player halfway through
    const float eased = progress*progress*(3.0f - 2.0f*progress);
    const float scale = base_scale*(1.0f + LIFT*std::sin(PI*progress));
    sprite.setRotation(sf::degrees(90.0f*(turns + eased)));
    sprite.setScale({scale, scale});
}

void Mirror::Draw(sf::RenderTarget &target) const {
    // A shadow that falls further away the higher the mirror is lifted
    if (IsRotating()) {
        const float height = std::sin(PI*progress);
        sf::RectangleShape shadow(bound.size);
        shadow.setOrigin(bound.size/2.0f);
        shadow.setPosition(sprite.getPosition() + bound.size*0.12f*height);
        shadow.setRotation(sprite.getRotation());
        shadow.setFillColor(sf::Color(0, 0, 0, 130));
        target.draw(shadow);
    }

    target.draw(sprite);
}
