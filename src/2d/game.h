#ifndef GAME
#define GAME

#include <optional>
#include <SFML/Graphics.hpp>
#include "background.h"
#include "board.h"
#include "menu.h"
#include "resource.h"

// Switches between the menu and the board
class Game {
    private:
        Resource resource;
        Background background;
        Menu menu;
        std::optional<Board> board;     // Empty while the menu is showing
        sf::Vector2f mouse;

    public:
        Game();
        void HandleEvent(const sf::Event &event, const sf::RenderTarget &target);
        void Update(float seconds);
        void Draw(sf::RenderTarget &target) const;
};

#endif
