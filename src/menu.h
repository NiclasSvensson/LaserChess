#ifndef MENU
#define MENU

#include <SFML/Graphics.hpp>
#include "button.h"
#include "resource.h"

class Menu {
    private:
        const Resource &resource;
        std::size_t size_index;
        Button start_button;
        Button size_button;

        void UpdateSizeLabel();

    public:
        Menu(const Resource &resource);
        int GetBoardSize() const;
        // True when the player pressed "start game"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
