#ifndef CONSTANTS
#define CONSTANTS

#include <SFML/Graphics.hpp>
#include "player.h"

const unsigned int WINDOW_WIDTH = 1440;
const unsigned int WINDOW_HEIGHT = 860;

// One "art pixel" in the UI is drawn as PIXEL x PIXEL screen pixels
const int PIXEL = 4;

// The board and the turrets around it are centered in the window and
// always fit inside a BOARD_AREA x BOARD_AREA square
const int BOARD_AREA = 812;

// Measured in sprite pixels
const int TILE_ART_SIZE = 32;
const int TILE_ART_GAP = 2;


// Palette, picked from the assets
const sf::Color COLOR_SPACE(9, 9, 28);
const sf::Color COLOR_NEBULA(42, 18, 72);
const sf::Color COLOR_SKY_RED(112, 16, 38);
const sf::Color COLOR_SKY_BLUE(14, 52, 132);
const sf::Color COLOR_SKY_GREEN(10, 88, 48);
const sf::Color COLOR_SKY_YELLOW(116, 82, 10);
const sf::Color COLOR_OUTLINE(5, 5, 14);
const sf::Color COLOR_METAL_DARK(38, 42, 62);
const sf::Color COLOR_METAL(50, 55, 80);
const sf::Color COLOR_METAL_LIGHT(126, 136, 168);
const sf::Color COLOR_HOVER(62, 58, 122);
const sf::Color COLOR_CYAN(70, 240, 255);
const sf::Color COLOR_TEXT(240, 255, 255);
const sf::Color COLOR_PINK(255, 90, 210);
const sf::Color COLOR_BEAM_RED(255, 56, 76);
const sf::Color COLOR_BEAM_BLUE(60, 130, 255);
const sf::Color COLOR_BEAM_GREEN(50, 225, 100);
const sf::Color COLOR_BEAM_YELLOW(255, 196, 40);
const sf::Color COLOR_WARNING(255, 120, 30);
const sf::Color COLOR_GOLD(255, 210, 80);
const sf::Color COLOR_PORTAL(120, 70, 220);
const sf::Color COLOR_PORTAL_LIGHT(170, 120, 255);
const sf::Color COLOR_PORTAL_DARK(34, 14, 70);

inline sf::Color PlayerColor(Side side) {
    switch (side) {
        case Side::Top: return COLOR_BEAM_RED;
        case Side::Right: return COLOR_BEAM_GREEN;
        case Side::Bottom: return COLOR_BEAM_BLUE;
        default: return COLOR_BEAM_YELLOW;
    }
}

// Mouse position that is never on top of anything
const sf::Vector2f MOUSE_NOWHERE(-1, -1);

#endif
