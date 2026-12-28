#ifndef PIXELTEXT
#define PIXELTEXT

#include <optional>
#include <string>
#include <SFML/Graphics.hpp>

// Built-in 5x7 pixel font. Supports A-Z, 0-9, 'x', ':', '-', '.', '!' and space.
// Each font pixel is drawn as scale x scale screen pixels.
sf::Vector2f PixelTextSize(const std::string &text, float scale);
// Distance from the start of one letter to the start of the next
float PixelTextAdvance(float scale);
// Font pixels with their center outside the clip area are left out
void DrawPixelText(sf::RenderTarget &target, const std::string &text,
                   sf::Vector2f position, float scale, sf::Color color,
                   const std::optional<sf::FloatRect> &clip = std::nullopt);

#endif
