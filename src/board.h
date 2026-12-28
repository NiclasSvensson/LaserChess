#ifndef BOARD
#define BOARD

#include <vector>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "mirror.h"
#include "resource.h"
#include "turret.h"

class Board {
    private:
        int size;
        std::vector<Mirror> mirrors;
        std::vector<Turret> turrets;
        Button back_button;

    public:
        Board(int size, const Resource &resource);
        int GetSize() const;
        // True when the player pressed "go back"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Update(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
