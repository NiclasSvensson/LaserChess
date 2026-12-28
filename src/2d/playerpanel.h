#ifndef PLAYERPANEL
#define PLAYERPANEL

#include <vector>
#include <SFML/Graphics.hpp>
#include "player.h"

const float PANEL_WIDTH = 280;
const float PANEL_HEIGHT = 152;

// Shows the name, clock and turrets of one player. "alive" has one entry per
// turret and "age" is a running time in seconds, used for blinking.
void DrawPlayerPanel(sf::RenderTarget &target, sf::Vector2f position, const Player &player,
                     const std::vector<bool> &alive, bool active, float age);

#endif
