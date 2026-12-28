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

    // The turret art points up
    auto add_turret = [&](const sf::Texture &texture, int row, int col, float degrees) {
        sf::Sprite turret(texture);
        turret.setOrigin(sf::Vector2f(texture.getSize())/2.0f);
        turret.setPosition(center(row, col));
        turret.setScale(sf::Vector2f(scale, scale));
        turret.setRotation(sf::degrees(degrees));
        turrets.push_back(turret);
    };

    for (int col = 0; col < size; col++) {
        add_turret(resource.TurretRed(), -1, col, 180);
        add_turret(resource.TurretBlue(), size, col, 0);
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

void Board::Update(float seconds) {
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds);
}

void Board::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    for (const sf::Sprite &turret : turrets)
        target.draw(turret);

    // Rotating mirrors are lifted, so they go on top of everything else
    for (const Mirror &mirror : mirrors) {
        if (!mirror.IsRotating())
            mirror.Draw(target);
    }
    for (const Mirror &mirror : mirrors) {
        if (mirror.IsRotating())
            mirror.Draw(target);
    }

    back_button.Draw(target, mouse);
}
