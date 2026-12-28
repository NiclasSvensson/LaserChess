#ifndef BOX
#define BOX

#include <SFML/Graphics.hpp>

void DrawRect(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size, sf::Color color);

// Outlined box with a bevel: "light" along the top and left, "dark" along the
// bottom and right
void DrawBox(sf::RenderTarget &target, sf::FloatRect bound, sf::Color fill,
             sf::Color light, sf::Color dark);

#endif
