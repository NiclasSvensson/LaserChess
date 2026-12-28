#ifndef PLAYERPANEL
#define PLAYERPANEL

#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

const float PANEL_WIDTH = 240;
const float PANEL_HEIGHT = 152;

struct Player {
    std::string name;
    sf::Color color;
    float seconds_left;
};

// Shows the name, clock and turrets of one player. "alive" has one entry per
// turret and "age" is a running time in seconds, used for blinking.
void DrawPlayerPanel(sf::RenderTarget &target, sf::Vector2f position, const Player &player,
                     const std::vector<bool> &alive, bool active, float age);

#endif
