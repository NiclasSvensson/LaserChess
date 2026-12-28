#include "box.h"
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

void Button::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    const bool hover = bound.contains(mouse);
    const bool down = hover && pressed;
    const float p = PIXEL;
    const sf::Vector2f pos = bound.position;
    const sf::Vector2f size = bound.size;

    // The bevel flips while the button is held down
    const sf::Color light = hover ? COLOR_CYAN : COLOR_METAL_LIGHT;
    DrawBox(target, bound, hover ? COLOR_HOVER : COLOR_METAL,
            down ? COLOR_METAL_DARK : light, down ? light : COLOR_METAL_DARK);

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
