#ifndef BUTTON
#define BUTTON

#include <string>
#include <SFML/Graphics.hpp>

class Button {
    private:
        sf::FloatRect bound;
        std::string label;
        bool pressed;

    public:
        Button(sf::FloatRect bound, const std::string &label);
        void SetLabel(const std::string &new_label);
        // True when the left button was both pressed and released on this button
        bool Clicked(const sf::Event &event, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
