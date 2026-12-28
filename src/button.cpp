#include "button.h"
#include "constants.h"
#include "pixeltext.h"

Button::Button(sf::FloatRect bound, const std::string &label)
    : bound(bound), label(label), pressed(false) {}

void Button::SetLabel(const std::string &new_label) {
    label = new_label;
}

bool Button::Clicked(const sf::Event &event, sf::Vector2f mouse) {
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
        press && press->button == sf::Mouse::Button::Left) {
        pressed = bound.contains(mouse);
    }

    if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>();
        release && release->button == sf::Mouse::Button::Left) {
        const bool clicked = pressed && bound.contains(mouse);
        pressed = false;
        return clicked;
    }

    return false;
}

static void DrawRect(sf::RenderTarget &target, sf::Vector2f position,
                     sf::Vector2f size, sf::Color color) {
    sf::RectangleShape shape(size);
    shape.setPosition(position);
    shape.setFillColor(color);
    target.draw(shape);
}

void Button::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    const bool hover = bound.contains(mouse);
    const bool down = hover && pressed;
    const float p = PIXEL;
    const sf::Vector2f pos = bound.position;
    const sf::Vector2f size = bound.size;

    // Outline, then a bevel that flips while the button is held down
    const sf::Color light = hover ? COLOR_CYAN : COLOR_METAL_LIGHT;
    DrawRect(target, pos, size, COLOR_OUTLINE);
    DrawRect(target, pos + sf::Vector2f(p, p), size - sf::Vector2f(2*p, 2*p),
             down ? COLOR_METAL_DARK : light);
    DrawRect(target, pos + sf::Vector2f(2*p, 2*p), size - sf::Vector2f(3*p, 3*p),
             down ? light : COLOR_METAL_DARK);
    DrawRect(target, pos + sf::Vector2f(2*p, 2*p), size - sf::Vector2f(4*p, 4*p),
             hover ? COLOR_HOVER : COLOR_METAL);

    // Centered label with a drop shadow, snapped to whole screen pixels
    const sf::Vector2f text_size = PixelTextSize(label, p);
    sf::Vector2f text_pos(
        static_cast<int>(pos.x + (size.x - text_size.x)/2),
        static_cast<int>(pos.y + (size.y - text_size.y)/2)
    );
    if (down)
        text_pos.y += p;

    DrawPixelText(target, label, text_pos + sf::Vector2f(p, p), p, COLOR_OUTLINE);
    DrawPixelText(target, label, text_pos, p, hover ? COLOR_CYAN : COLOR_TEXT);
}
