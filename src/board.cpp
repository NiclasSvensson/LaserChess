#include <algorithm>
#include <set>
#include <tuple>
#include "board.h"
#include "constants.h"

const int PITCH = TILE_ART_SIZE + TILE_ART_GAP;

// Distances from the center of a tile, in sprite pixels
const float TILE_EDGE = TILE_ART_SIZE/2.0f;
const float CELL_EDGE = PITCH/2.0f;         // Halfway to the next tile
const float MIRROR_COVER = 6;               // Tunnel hidden behind the mirror
const float PORTAL_OFFSET = CELL_EDGE + 7;
const float BACK_MIRROR = TILE_EDGE + 1;    // Front of the mirror behind a turret

Board::Board(int size, const Resource &resource)
    : resource(resource),
      size(size),
      // Room for the mirrors plus one row of turrets on each side. The scale is
      // a whole number, which keeps every sprite pixel equally big.
      scale(BOARD_AREA/((size + 2)*PITCH - TILE_ART_GAP)),
      back_button({{12, WINDOW_HEIGHT - 84}, {208, 64}}, "GO BACK")
{
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++)
            mirrors.emplace_back(resource.Mirror(), Center(row, col), scale);
    }

    for (int col = 0; col < size; col++) {
        turrets.emplace_back(resource.TurretRed(), resource.TurretRedBroken(),
                             COLOR_BEAM_RED, Center(-1, col), scale, 180);
        turrets.emplace_back(resource.TurretBlue(), resource.TurretBlueBroken(),
                             COLOR_BEAM_BLUE, Center(size, col), scale, 0);
    }
}

int Board::GetSize() const {
    return size;
}

sf::Vector2f Board::Center(int row, int col) const {
    return {
        WINDOW_WIDTH/2.0f + (col - (size - 1)/2.0f)*PITCH*scale,
        WINDOW_HEIGHT/2.0f + (row - (size - 1)/2.0f)*PITCH*scale
    };
}

bool Board::IsBusy() const {
    return laser || shooter;
}

// Works out the whole path of the laser and what it hits
void Board::Fire(int index) {
    const bool from_top = index % 2 == 0;
    int row = from_top ? -1 : size;
    int col = index/2;
    sf::Vector2i dir(0, from_top ? 1 : -1);

    // A point some sprite pixels from the center of the current tile
    auto point = [&](sf::Vector2i direction, float distance) {
        return Center(row, col) + sf::Vector2f(direction)*(distance*scale);
    };

    const sf::Vector2f shooter_center = Center(row, col);
    const sf::Vector2f muzzle = point(dir, TILE_EDGE);
    std::set<std::tuple<int, int, int, int>> visited;

    target.reset();
    laser.emplace(turrets[index].GetBeamColor(), scale);
    laser->AddSegment(muzzle, point(dir, CELL_EDGE));

    while (true) {
        row += dir.y;
        col += dir.x;

        // Out through one side and in through the other
        if (col < 0 || col >= size) {
            const sf::Vector2f exit = point(dir, -CELL_EDGE);
            col = (col + size) % size;
            const sf::Vector2f entry = point(dir, -CELL_EDGE);
            const sf::Vector2f depth = sf::Vector2f(dir)*((PORTAL_OFFSET - CELL_EDGE)*scale);

            laser->AddSegment(exit, exit + depth);
            laser->AddPortalPair(exit + depth, entry - depth);
            laser->AddSegment(entry - depth, entry);
        }

        if (row < 0 || row >= size) {
            const int hit = 2*col + (row < 0 ? 0 : 1);

            if (turrets[hit].IsBroken()) {
                // Bounce on the mirror behind it, all the way back to the shooter
                laser->AddSegment(point(dir, -CELL_EDGE), point(dir, BACK_MIRROR));
                laser->Retrace();
                laser->AddSegment(muzzle, shooter_center);
                target = index;
            } else {
                laser->AddSegment(point(dir, -CELL_EDGE), Center(row, col));
                target = hit;
            }
            return;
        }

        // Same tile and direction as before: the laser is stuck in a loop and
        // would go on forever, so let it burn out without hitting anything
        if (!visited.insert({row, col, dir.x, dir.y}).second)
            return;

        const Mirror &mirror = mirrors[row*size + col];
        if (mirror.LetsThrough(dir)) {
            laser->AddSegment(point(dir, -CELL_EDGE), point(dir, -MIRROR_COVER));
            laser->AddSegment(point(dir, -MIRROR_COVER), point(dir, MIRROR_COVER), false);
            laser->AddSegment(point(dir, MIRROR_COVER), point(dir, CELL_EDGE));
        } else {
            laser->AddSegment(point(dir, -CELL_EDGE), Center(row, col));
            dir = mirror.Bounce(dir);
            laser->AddSegment(Center(row, col), point(dir, CELL_EDGE));
        }
    }
}

bool Board::HandleEvent(const sf::Event &event, sf::Vector2f mouse) {
    // The board is locked while a laser is on its way
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
        press && press->button == sf::Mouse::Button::Left && !IsBusy()) {
        for (Mirror &mirror : mirrors) {
            if (mirror.Contains(mouse))
                mirror.Rotate();
        }

        for (std::size_t i = 0; i < turrets.size(); i++) {
            if (turrets[i].Contains(mouse) && !turrets[i].IsBroken())
                shooter = static_cast<int>(i);
        }
    }

    return back_button.Clicked(event, mouse);
}

void Board::Update(float seconds, sf::Vector2f mouse) {
    const sf::Vector2f tile_mouse = IsBusy() ? MOUSE_NOWHERE : mouse;
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds, tile_mouse);
    for (Turret &turret : turrets)
        turret.Update(seconds, tile_mouse);

    for (Explosion &explosion : explosions)
        explosion.Update(seconds);
    explosions.erase(
        std::remove_if(explosions.begin(), explosions.end(),
                       [](const Explosion &explosion) { return explosion.IsDone(); }),
        explosions.end()
    );

    if (laser) {
        laser->Update(seconds);

        if (laser->HasArrived() && target) {
            turrets[*target].Break();
            const int row = *target % 2 == 0 ? -1 : size;
            explosions.emplace_back(resource.Explosion(), Center(row, *target/2), scale);
            target.reset();
        }
        if (laser->IsDone())
            laser.reset();
    }

    // Mirrors that are still turning get to finish before the shot
    const bool turning = std::any_of(mirrors.begin(), mirrors.end(),
                                     [](const Mirror &mirror) { return mirror.IsRotating(); });
    if (shooter && !turning) {
        Fire(*shooter);
        shooter.reset();
    }
}

// The mirrors behind the turrets, drawn like the bar in the mirror art
void Board::DrawBackMirrors(sf::RenderTarget &target) const {
    const sf::Color stripes[] = {
        COLOR_TEXT, sf::Color(120, 215, 255), sf::Color(120, 120, 245), sf::Color(96, 60, 190)
    };
    const float width = 26;
    const float cap = 2;

    auto draw = [&](sf::Vector2f center, float w, float h, sf::Color color) {
        sf::RectangleShape rect(sf::Vector2f(w, h)*static_cast<float>(scale));
        rect.setOrigin(rect.getSize()/2.0f);
        rect.setPosition(center);
        rect.setFillColor(color);
        target.draw(rect);
    };

    for (int col = 0; col < size; col++) {
        for (const int side : {-1, 1}) {
            const sf::Vector2f center = Center(side < 0 ? -1 : size, col);
            auto offset = [&](float x, float y) {
                return center + sf::Vector2f(x, side*y)*static_cast<float>(scale);
            };

            for (int i = 0; i < 4; i++)
                draw(offset(0, BACK_MIRROR + i + 0.5f), width, 1, stripes[i]);
            for (const int end : {-1, 1})
                draw(offset(end*(width + cap)/2, BACK_MIRROR + 2), cap, 4, COLOR_PINK);
        }
    }
}

void Board::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    DrawBackMirrors(target);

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

    if (laser)
        laser->Draw(target);
    for (const Explosion &explosion : explosions)
        explosion.Draw(target);

    back_button.Draw(target, mouse);
}
