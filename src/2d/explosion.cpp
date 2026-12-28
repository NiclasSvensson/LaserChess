#include "explosion.h"

const int FRAME_SIZE = 64;
const int FRAME_COUNT = 9;
const float FRAME_SECONDS = 0.08f;

Explosion::Explosion(const sf::Texture &texture, sf::Vector2f center, float scale)
    : sprite(texture, sf::IntRect({0, 0}, {FRAME_SIZE, FRAME_SIZE})), age(0)
{
    // 1.5 times as wide as a turret
    sprite.setOrigin({FRAME_SIZE/2.0f, FRAME_SIZE/2.0f});
    sprite.setPosition(center);
    sprite.setScale({0.75f*scale, 0.75f*scale});
}

void Explosion::Update(float seconds) {
    age += seconds;

    const int frame = static_cast<int>(age/FRAME_SECONDS);
    sprite.setTextureRect(sf::IntRect({0, frame*FRAME_SIZE}, {FRAME_SIZE, FRAME_SIZE}));
}

bool Explosion::IsDone() const {
    return age >= FRAME_COUNT*FRAME_SECONDS;
}

void Explosion::Draw(sf::RenderTarget &target) const {
    if (!IsDone())
        target.draw(sprite);
}
