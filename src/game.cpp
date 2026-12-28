#include "game.h"

Game::Game() : menu(resource), mouse(-1, -1) {}

void Game::HandleEvent(const sf::Event &event, const sf::RenderTarget &target) {
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
        mouse = target.mapPixelToCoords(moved->position);
    else if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>())
        mouse = target.mapPixelToCoords(press->position);
    else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>())
        mouse = target.mapPixelToCoords(release->position);
    else if (event.is<sf::Event::MouseLeft>())
        mouse = {-1, -1};

    if (board) {
        if (board->HandleEvent(event, mouse))
            board.reset();
    } else if (menu.HandleEvent(event, mouse)) {
        board.emplace(menu.GetBoardSize(), resource);
    }
}

void Game::Update(float seconds) {
    if (board)
        board->Update(seconds, mouse);
}

void Game::Draw(sf::RenderTarget &target) const {
    background.Draw(target);

    if (board)
        board->Draw(target, mouse);
    else
        menu.Draw(target, mouse);
}
