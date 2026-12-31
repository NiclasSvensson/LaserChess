#ifndef BOARD
#define BOARD

#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "computerplayer.h"
#include "explosion.h"
#include "laser.h"
#include "mirror.h"
#include "playerpanel.h"
#include "resource.h"
#include "rules.h"
#include "turret.h"
#include "victory.h"

// Shows a game on the screen: draws it, animates the moves and handles clicks
class Board {
    private:
        const Resource &resource;
        Rules rules;
        std::optional<ComputerPlayer> computer;     // Empty when people play each other
        int size;
        int scale;                          // Size of one sprite pixel on the screen
        std::vector<Mirror> mirrors;        // Row by row
        std::vector<Turret> turrets;        // In the same order as in the rules
        std::vector<Explosion> explosions;
        std::optional<Laser> laser;         // Empty when nobody is shooting
        std::optional<int> target;          // Turret the current laser will break
        bool acting;                        // True from a move until its animation ends
        std::optional<Victory> victory;     // Empty until somebody has won
        std::vector<float> spin_delays;     // Per mirror, for the winning animation
        float break_delay;
        float age;
        Button back_button;

        sf::Vector2f Center(Cell cell) const;
        sf::Vector2f TurretCenter(int index) const;
        void BreakTurret(int index);
        void EndTurn();
        void UpdateVictory(float seconds);
        void Fire(int index);
        void Rotate(Cell cell);
        bool IsComputerTurn() const;
        void DrawTurretGlow(sf::RenderTarget &target) const;
        void DrawBackMirrors(sf::RenderTarget &target) const;

    public:
        Board(int size, int minutes, int player_count, const Resource &resource,
              Difficulty difficulty, std::shared_ptr<const Network> network);
        int GetSize() const;
        Side GetActiveSide() const;
        // True when the player pressed "go back"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Update(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
