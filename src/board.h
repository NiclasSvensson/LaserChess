#ifndef BOARD
#define BOARD

#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "explosion.h"
#include "laser.h"
#include "mirror.h"
#include "resource.h"
#include "turret.h"

class Board {
    private:
        const Resource &resource;
        int size;
        int scale;                          // Size of one sprite pixel on the screen
        std::vector<Mirror> mirrors;        // Row by row
        std::vector<Turret> turrets;        // Top and bottom turret of each column in turn
        std::vector<Explosion> explosions;
        std::optional<Laser> laser;         // Empty when nobody is shooting
        std::optional<int> shooter;         // Turret waiting for mirrors to stop turning
        std::optional<int> target;          // Turret the current laser will break
        Button back_button;

        // Row and column 0 to size-1 are mirrors, row -1 and size are turrets
        sf::Vector2f Center(int row, int col) const;
        bool IsBusy() const;
        void Fire(int index);
        void DrawBackMirrors(sf::RenderTarget &target) const;

    public:
        Board(int size, const Resource &resource);
        int GetSize() const;
        // True when the player pressed "go back"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Update(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
