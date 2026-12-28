#ifndef PLAYER
#define PLAYER

#include <string>
#include <SFML/Graphics.hpp>

// The side of the board where a player has their turrets
enum class Side { Top, Right, Bottom, Left };

struct Player {
    std::string name;
    sf::Color color;
    Side side;
    float seconds_left;
    bool out = false;           // Has lost, and is skipped from now on
};

// One step on the board from the given side towards the middle
inline sf::Vector2i Inward(Side side) {
    switch (side) {
        case Side::Top: return {0, 1};
        case Side::Right: return {-1, 0};
        case Side::Bottom: return {0, -1};
        default: return {1, 0};
    }
}

#endif
