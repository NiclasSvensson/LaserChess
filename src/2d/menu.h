#ifndef MENU
#define MENU

#include <map>
#include <memory>
#include <SFML/Graphics.hpp>
#include "button.h"
#include "computerplayer.h"
#include "resource.h"

class Menu {
    private:
        const Resource &resource;
        std::size_t size_index;
        std::size_t minutes_index;
        std::size_t players_index;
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
        Menu(const Resource &resource);
        int GetBoardSize() const;
        int GetMinutes() const;
        int GetPlayers() const;
        // Off if there is no network for this number of players
        Difficulty GetDifficulty() const;
        std::shared_ptr<const Network> GetNetwork() const;
        // True when the player pressed "start game"
        bool HandleEvent(const sf::Event &event, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target, sf::Vector2f mouse) const;
};

#endif
