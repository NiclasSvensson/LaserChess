#include <SFML/Graphics.hpp>
#include "constants.h"
#include "game.h"

int main() {
    sf::RenderWindow window(
        sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
        "Laser Chess",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    Game game;
    sf::Clock clock;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            game.HandleEvent(*event, window);
        }

        game.Update(clock.restart().asSeconds());

        window.clear();
        game.Draw(window);
        window.display();
    }

    return 0;
}
