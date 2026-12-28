#include <algorithm>
#include "board.h"
#include "constants.h"

Board::Board(int size, const Resource &resource)
    : size(size),
      back_button({{12, WINDOW_HEIGHT - 84}, {208, 64}}, "GO BACK")
{
    // Room for the mirrors plus one row of turrets on each side. The scale is
    // a whole number, which keeps every sprite pixel equally big.
    const int pitch = TILE_ART_SIZE + TILE_ART_GAP;
    const int scale = BOARD_AREA/((size + 2)*pitch - TILE_ART_GAP);

    // Row and column 0 to size-1 are mirrors, -1 and size are just outside
    auto center = [&](int row, int col) {
        return sf::Vector2f(
            WINDOW_WIDTH/2.0f + (col - (size - 1)/2.0f)*pitch*scale,
            WINDOW_HEIGHT/2.0f + (row - (size - 1)/2.0f)*pitch*scale
        );
    };

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++)
            mirrors.emplace_back(resource.Mirror(), center(row, col), scale);
    }

    for (int col = 0; col < size; col++) {
        turrets.emplace_back(resource.TurretRed(), center(-1, col), scale, 180);
        turrets.emplace_back(resource.TurretBlue(), center(size, col), scale, 0);
    }
}

int Board::GetSize() const {
    return size;
}

bool Board::HandleEvent(const sf::Event &event, sf::Vector2f mouse) {
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
        press && press->button == sf::Mouse::Button::Left) {
        for (Mirror &mirror : mirrors) {
            if (mirror.Contains(mouse))
                mirror.Rotate();
        }
    }

    return back_button.Clicked(event, mouse);
}

void Board::Update(float seconds, sf::Vector2f mouse) {
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds, mouse);
    for (Turret &turret : turrets)
        turret.Update(seconds, mouse);
}

void Board::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    // Draw the lowest tiles first, so lifted ones end up on top
    std::vector<const Tile*> tiles;
    for (const Mirror &mirror : mirrors)
        tiles.push_back(&mirror);
    for (const Turret &turret : turrets)
        tiles.push_back(&turret);

    std::stable_sort(tiles.begin(), tiles.end(), [](const Tile *a, const Tile *b) {
        return a->Height() < b->Height();
    });
    for (const Tile *tile : tiles)
        tile->Draw(target);

    back_button.Draw(target, mouse);
}
