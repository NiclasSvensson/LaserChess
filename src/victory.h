#ifndef VICTORY
#define VICTORY

#include <random>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

// The winning show: the winner's turrets launch fireworks while a laser cuts
// across the screen and splits open to reveal who won
class Victory {
    private:
        struct Rocket {
            sf::Vector2f position;
            float distance;     // Left to travel before it bursts
        };

        struct Spark {
            sf::Vector2f position;
            sf::Vector2f velocity;
            sf::Color color;
            float age;
            float life;
        };

        std::string title;
        std::string reason;
        sf::Color color;
        std::vector<sf::Vector2f> launchers;
        float direction;        // 1 = rockets fly down, -1 = up
        float age;              // Negative until the show begins
        float next_rocket;
        std::vector<Rocket> rockets;
        std::vector<Spark> sparks;
        std::mt19937 gen;

        float Random(float low, float high);
        void Burst(sf::Vector2f position);
        void DrawBanner(sf::RenderTarget &target) const;

    public:
        Victory(const std::string &title, const std::string &reason, sf::Color color,
                const std::vector<sf::Vector2f> &launchers, float direction, float delay);
        bool HasStarted() const;
        void Update(float seconds);
        void Draw(sf::RenderTarget &target) const;
};

#endif
