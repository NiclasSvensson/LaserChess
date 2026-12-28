#include "box.h"
#include "constants.h"

void DrawRect(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size, sf::Color color) {
    sf::RectangleShape shape(size);
    shape.setPosition(position);
    shape.setFillColor(color);
    target.draw(shape);
}

void DrawBox(sf::RenderTarget &target, sf::FloatRect bound, sf::Color fill,
             sf::Color light, sf::Color dark) {
    const float p = PIXEL;
    const sf::Vector2f pos = bound.position;
    const sf::Vector2f size = bound.size;

    DrawRect(target, pos, size, COLOR_OUTLINE);
    DrawRect(target, pos + sf::Vector2f(p, p), size - sf::Vector2f(2*p, 2*p), light);
    DrawRect(target, pos + sf::Vector2f(2*p, 2*p), size - sf::Vector2f(3*p, 3*p), dark);
    DrawRect(target, pos + sf::Vector2f(2*p, 2*p), size - sf::Vector2f(4*p, 4*p), fill);
}
