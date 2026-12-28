#ifndef BOARD
#define BOARD

#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "explosion.h"
#include "laser.h"
#include "mirror.h"
#include "player.h"
#include "playerpanel.h"
#include "resource.h"
#include "turret.h"
#include "victory.h"

// Each player has turrets along one side of the board. A turn is one rotated
// mirror or one shot, and the last player with working turrets wins. With two
// players the empty sides are connected by portals.
class Board {
    private:
        const Resource &resource;
        int size;
        int scale;                          // Size of one sprite pixel on the screen
        std::vector<Mirror> mirrors;        // Row by row
        std::vector<Turret> turrets;        // All turrets of the first player, then the next
        std::vector<Explosion> explosions;
        std::optional<Laser> laser;         // Empty when nobody is shooting
        std::optional<int> target;          // Turret the current laser will break
        std::vector<Player> players;        // In turn order
        int active_player;                  // The winner when the game is over
        bool acting;                        // True from a move until its animation ends
        std::optional<Victory> victory;     // Empty until somebody has won
        std::vector<float> spin_delays;     // Per mirror, for the winning animation
        float break_delay;
        float age;
        Button back_button;

        // Row and column 0 to size-1 are mirrors, row -1 and size are turrets
        sf::Vector2f Center(int row, int col) const;
        // Turret number 0 to size-1 along a side, as {column, row}
        sf::Vector2i TurretCell(Side side, int number) const;
        std::optional<int> FindTurret(int row, int col) const;
        int Owner(int turret) const;
        sf::Vector2f TurretCenter(int index) const;
        int CountTurrets(int player) const;
        void BreakTurret(int index);
        void EndTurn();
        void NextPlayer();
        void Win(int winner, const std::string &reason);
        void UpdateVictory(float seconds);
        void Fire(int index);
        void DrawTurretGlow(sf::RenderTarget &target) const;
        void DrawBackMirrors(sf::RenderTarget &target) const;

    public:
        Board(int size, int minutes, int player_count, const Resource &resource);
        int GetSize() const;
        Side GetActiveSide() const;
        // True when the player pressed "go back"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Update(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
