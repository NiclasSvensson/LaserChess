#include <string>
#include "constants.h"
#include "menu.h"
#include "pixeltext.h"
#include "rules.h"

const float BUTTON_WIDTH = 520;
const float BUTTON_HEIGHT = 72;
const float BUTTON_LEFT = (WINDOW_WIDTH - BUTTON_WIDTH)/2;
const float START_TOP = 236;
const float BUTTON_STEP = BUTTON_HEIGHT + 16;
const float SIZE_TOP = START_TOP + BUTTON_STEP;
const float MINUTES_TOP = SIZE_TOP + BUTTON_STEP;
const float PLAYERS_TOP = MINUTES_TOP + BUTTON_STEP;
const float COMPUTER_TOP = PLAYERS_TOP + BUTTON_STEP;
const float TURRETS_TOP = COMPUTER_TOP + BUTTON_HEIGHT + 36;

Menu::Menu(const Resource &resource)
    : resource(resource),
      size_index(0),
      minutes_index(0),
      players_index(0),
      start_button({{BUTTON_LEFT, START_TOP}, {BUTTON_WIDTH, BUTTON_HEIGHT}}, "START GAME"),
      size_button({{BUTTON_LEFT, SIZE_TOP}, {BUTTON_WIDTH, BUTTON_HEIGHT}}, ""),
      minutes_button({{BUTTON_LEFT, MINUTES_TOP}, {BUTTON_WIDTH, BUTTON_HEIGHT}}, ""),
      players_button({{BUTTON_LEFT, PLAYERS_TOP}, {BUTTON_WIDTH, BUTTON_HEIGHT}}, ""),
      computer_button({{BUTTON_LEFT, COMPUTER_TOP}, {BUTTON_WIDTH, BUTTON_HEIGHT}}, ""),
      difficulty(Difficulty::Off)
{
    for (const int players : PLAYER_COUNTS)
        networks[players] = LoadNetwork(ASSET_DIR, players);
    UpdateLabels();
}

void Menu::UpdateLabels() {
    const std::string size = std::to_string(GetBoardSize());
    size_button.SetLabel("BOARD SIZE: " + size + "x" + size);
    minutes_button.SetLabel("TIME: " + std::to_string(GetMinutes()) + " MIN EACH");
    players_button.SetLabel("PLAYERS: " + std::to_string(GetPlayers()));
    computer_button.SetLabel("COMPUTER: " + (GetNetwork() ? DifficultyName(difficulty) : "NOT TRAINED"));
}

int Menu::GetBoardSize() const {
    return BOARD_SIZES[size_index];
}

int Menu::GetMinutes() const {
    return PLAYER_MINUTES[minutes_index];
}

int Menu::GetPlayers() const {
    return PLAYER_COUNTS[players_index];
}

Difficulty Menu::GetDifficulty() const {
    return GetNetwork() ? difficulty : Difficulty::Off;
}

std::shared_ptr<const Network> Menu::GetNetwork() const {
    return networks.at(GetPlayers());
}

bool Menu::HandleEvent(const sf::Event &event, sf::Vector2f mouse) {
    if (size_button.Clicked(event, mouse)) {
        size_index = (size_index + 1) % BOARD_SIZES.size();
        UpdateLabels();
    }

    if (minutes_button.Clicked(event, mouse)) {
        minutes_index = (minutes_index + 1) % PLAYER_MINUTES.size();
        UpdateLabels();
    }

    if (players_button.Clicked(event, mouse)) {
        players_index = (players_index + 1) % PLAYER_COUNTS.size();
        UpdateLabels();
    }

    if (computer_button.Clicked(event, mouse)) {
        difficulty = static_cast<Difficulty>((static_cast<int>(difficulty) + 1) % 4);
        UpdateLabels();
    }

    return start_button.Clicked(event, mouse);
}

void Menu::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    // Title with a chunky extruded edge
    const std::string title = "LASER CHESS";
    const float scale = 10;
    const sf::Vector2f position((WINDOW_WIDTH - PixelTextSize(title, scale).x)/2, 100);

    for (int depth = 3; depth >= 1; depth--) {
        DrawPixelText(target, title, position + sf::Vector2f(0, depth*PIXEL), scale,
                      depth == 3 ? COLOR_OUTLINE : sf::Color(72, 52, 170));
    }
    DrawPixelText(target, title, position, scale, COLOR_CYAN);

    start_button.Draw(target, mouse);
    size_button.Draw(target, mouse);
    minutes_button.Draw(target, mouse);
    players_button.Draw(target, mouse);
    computer_button.Draw(target, mouse);

    // The turrets lined up along the bottom, dark if they are not in the game
    const sf::Texture* turrets[] = {
        &resource.TurretRed(), &resource.TurretBlue(),
        &resource.TurretGreen(), &resource.TurretYellow()
    };
    const float turret_size = TILE_ART_SIZE*3;
    const float gap = (BUTTON_WIDTH - 4*turret_size)/3;

    for (int i = 0; i < 4; i++) {
        sf::Sprite sprite(*turrets[i]);
        sprite.setScale({3, 3});
        sprite.setPosition({static_cast<float>(static_cast<int>(BUTTON_LEFT + i*(turret_size + gap))), TURRETS_TOP});
        if (i >= GetPlayers())
            sprite.setColor(sf::Color(80, 80, 80));
        target.draw(sprite);
    }
}
