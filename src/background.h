#ifndef BACKGROUND
#define BACKGROUND

#include <array>
#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>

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
        std::array<sf::Texture, 2> player_skies;
        std::array<float, 2> player_light;      // 0-1, how visible each sky is
        std::vector<Star> stars;
        sf::Clock clock;

    public:
        Background();
        void Update(float seconds, std::optional<int> active_player);
        void Draw(sf::RenderTarget &target) const;
};

#endif
