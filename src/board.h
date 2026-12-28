#ifndef BOARD
#define BOARD

#include <array>
#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "explosion.h"
#include "laser.h"
#include "mirror.h"
#include "playerpanel.h"
#include "resource.h"
#include "turret.h"
#include "victory.h"

// Player 0 is red with the turrets on top, player 1 is blue with the turrets
// at the bottom. A turn is one rotated mirror or one shot.
class Board {
    private:
        const Resource &resource;
        int size;
        int scale;                          // Size of one sprite pixel on the screen
        std::vector<Mirror> mirrors;        // Row by row
        std::vector<Turret> turrets;        // Top and bottom turret of each column in turn
        std::vector<Explosion> explosions;
        std::optional<Laser> laser;         // Empty when nobody is shooting
        std::optional<int> target;          // Turret the current laser will break
        std::array<Player, 2> players;
        int active_player;                  // The winner when the game is over
        bool acting;                        // True from a move until its animation ends
        std::optional<Victory> victory;     // Empty until somebody has won
        std::vector<float> spin_delays;     // Per mirror, for the winning animation
        float break_delay;
        float age;
        Button back_button;

        // Row and column 0 to size-1 are mirrors, row -1 and size are turrets
        sf::Vector2f Center(int row, int col) const;
        // Turret index/2 is the column and index % 2 is the player
        sf::Vector2f TurretCenter(int index) const;
        int CountTurrets(int player) const;
        void BreakTurret(int index);
        void EndTurn();
        void Win(int winner, const std::string &reason);
        void UpdateVictory(float seconds);
        void Fire(int index);
        void DrawTurretGlow(sf::RenderTarget &target) const;
        void DrawBackMirrors(sf::RenderTarget &target) const;

    public:
        Board(int size, int minutes, const Resource &resource);
        int GetSize() const;
        int GetActivePlayer() const;
        // True when the player pressed "go back"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Update(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
