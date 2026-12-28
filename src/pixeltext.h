#ifndef PIXELTEXT
#define PIXELTEXT

#include <string>
#include <SFML/Graphics.hpp>

// Built-in 5x7 pixel font. Supports A-Z, 0-9, 'x', ':', '-', '.', '!' and space.
// Each font pixel is drawn as scale x scale screen pixels.
sf::Vector2f PixelTextSize(const std::string &text, float scale);
void DrawPixelText(sf::RenderTarget &target, const std::string &text,
                   sf::Vector2f position, float scale, sf::Color color);

#endif
