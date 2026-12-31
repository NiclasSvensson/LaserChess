#ifndef MENU
#define MENU

#include <map>
#include <memory>
#include "computerplayer.h"
#include "models.h"
#include "renderer.h"
#include "ui.h"

// The start screen, with a turret on display next to the buttons
class Menu {
    private:
        const Models &models;
        std::size_t size_index;
        std::size_t minutes_index;
        std::size_t players_index;
        float age;
        Button start_button;
        Button size_button;
        Button minutes_button;
        Button players_button;
        Button computer_button;
        Difficulty difficulty;
        // Per number of players. Null if that network is missing.
        std::map<int, std::shared_ptr<const Network>> networks;

        void UpdateLabels();

    public:
        explicit Menu(const Models &models);
        int GetBoardSize() const;
        int GetMinutes() const;
        int GetPlayers() const;
        // Off if there is no network for this number of players
        Difficulty GetDifficulty() const;
        std::shared_ptr<const Network> GetNetwork() const;
        // Returns true when the player pressed "start game"
        bool Update(float seconds);
        void Draw(Renderer &renderer) const;
        void DrawInterface() const;
};

#endif
