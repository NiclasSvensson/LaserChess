#ifndef EXPLOSION
#define EXPLOSION

#include <SFML/Graphics.hpp>

// Plays the explosion sprite sheet once, frames stacked from top to bottom
class Explosion {
    private:
        sf::Sprite sprite;
        float age;

    public:
        Explosion(const sf::Texture &texture, sf::Vector2f center, float scale);
        void Update(float seconds);
        bool IsDone() const;
        void Draw(sf::RenderTarget &target) const;
};

#endif
