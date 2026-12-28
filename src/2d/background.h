#ifndef BACKGROUND
#define BACKGROUND

#include <array>
#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>
#include "player.h"

// Pixelated space: a dithered purple nebula with twinkling stars. During a game
// the sky is lit up from the side of the player whose turn it is.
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
        std::array<sf::Texture, 4> player_skies;    // In the same order as Side
        std::array<float, 4> player_light;          // 0-1, how visible each sky is
        std::vector<Star> stars;
        sf::Clock clock;

    public:
        Background();
        void Update(float seconds, std::optional<Side> active_side);
        void Draw(sf::RenderTarget &target) const;
};

#endif
