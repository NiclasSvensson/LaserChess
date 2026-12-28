#ifndef BACKGROUND
#define BACKGROUND

#include <vector>
#include <SFML/Graphics.hpp>

// Pixelated space: a dithered purple nebula with twinkling stars
class Background {
    private:
        struct Star {
            sf::Vector2f position;
            sf::Color color;
            float speed;
            float phase;
            bool big;
        };

        sf::Texture nebula;
        std::vector<Star> stars;
        sf::Clock clock;

    public:
        Background();
        void Draw(sf::RenderTarget &target) const;
};

#endif
