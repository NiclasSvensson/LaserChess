#include <algorithm>
#include <cmath>
#include "board.h"
#include "constants.h"

const int PITCH = TILE_ART_SIZE + TILE_ART_GAP;

// Distances from the center of a tile, in sprite pixels
const float TILE_EDGE = TILE_ART_SIZE/2.0f;
const float CELL_EDGE = PITCH/2.0f;         // Halfway to the next tile
const float MIRROR_COVER = 8;               // Tunnel hidden behind the mirror, which
                                            // is on the side away from the exit
const float PORTAL_OFFSET = CELL_EDGE + 7;
const float BACK_MIRROR = TILE_EDGE + 1;    // Front of the mirror behind a turret

const float CHAIN_SECONDS = 0.15f;          // Between the loser's exploding turrets
const float WAVE_SECONDS = 0.07f;           // Between the rows when the mirrors spin
const float WAVE_INTERVAL = 3.5f;

Board::Board(int size, int minutes, int player_count, const Resource &resource,
             Difficulty difficulty, std::shared_ptr<const Network> network)
    : resource(resource),
      rules(size, minutes, player_count),
      size(size),
      // Room for the mirrors plus one row of turrets on each side. The scale is
      // a whole number, which keeps every sprite pixel equally big.
      scale(BOARD_AREA/((size + 2)*PITCH - TILE_ART_GAP)),
      acting(false),
      break_delay(0),
      age(0),
      back_button({{12, WINDOW_HEIGHT - 84}, {208, 64}}, "GO BACK")
{
    if (difficulty != Difficulty::Off)
        computer.emplace(network, difficulty);

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const Cell cell{col, row};
            mirrors.emplace_back(resource.Mirror(), Center(cell), scale, rules.GetTurns(cell));
        }
    }

    for (int i = 0; i < rules.GetTurretCount(); i++) {
        const Side side = rules.GetPlayers()[rules.GetOwner(i)].side;
        const sf::Texture* texture = nullptr;
        const sf::Texture* broken = nullptr;
        float degrees = 0;      // The turret art points up

        switch (side) {
            case Side::Top:
                texture = &resource.TurretRed();
                broken = &resource.TurretRedBroken();
                degrees = 180;
                break;
            case Side::Right:
                texture = &resource.TurretGreen();
                broken = &resource.TurretGreenBroken();
                degrees = 270;
                break;
            case Side::Bottom:
                texture = &resource.TurretBlue();
                broken = &resource.TurretBlueBroken();
                degrees = 0;
                break;
            case Side::Left:
                texture = &resource.TurretYellow();
                broken = &resource.TurretYellowBroken();
                degrees = 90;
                break;
        }

        turrets.emplace_back(*texture, *broken, PlayerColor(side), TurretCenter(i), scale, degrees);
    }
}

int Board::GetSize() const {
    return size;
}

Side Board::GetActiveSide() const {
    return rules.GetPlayers()[rules.GetActivePlayer()].side;
}

sf::Vector2f Board::Center(Cell cell) const {
    return {
        WINDOW_WIDTH/2.0f + (cell.col - (size - 1)/2.0f)*PITCH*scale,
        WINDOW_HEIGHT/2.0f + (cell.row - (size - 1)/2.0f)*PITCH*scale
    };
}

sf::Vector2f Board::TurretCenter(int index) const {
    return Center(rules.GetTurretCell(index));
}

void Board::BreakTurret(int index) {
    rules.Break(index);
    turrets[index].Break();
    explosions.emplace_back(resource.Explosion(), TurretCenter(index), scale);
}

void Board::EndTurn() {
    acting = false;
    rules.EndTurn();
    if (!rules.IsOver())
        return;

    const Player &winner = rules.GetPlayers()[rules.GetActivePlayer()];
    const Cell inward = Inward(winner.side);

    std::vector<sf::Vector2f> launchers;
    for (int i = 0; i < rules.GetTurretCount(); i++) {
        if (rules.GetOwner(i) == rules.GetActivePlayer() && !rules.IsBroken(i))
            launchers.push_back(TurretCenter(i));
    }
    victory.emplace(winner.name + " WINS!", rules.GetWinReason(), PlayerColor(winner.side),
                    launchers, sf::Vector2f(inward.col, inward.row));

    // The mirrors spin in a wave that starts at the winner's side
    const float middle = (size - 1)/2.0f;
    spin_delays.clear();
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const float x = col - middle;
            const float y = row - middle;
            const float away = middle + x*inward.col + y*inward.row;
            const float from_middle = std::abs(x*inward.row + y*inward.col);
            spin_delays.push_back((away + 0.5f*from_middle)*WAVE_SECONDS);
        }
    }
}

void Board::UpdateVictory(float seconds) {
    victory->Update(seconds);

    for (std::size_t i = 0; i < mirrors.size(); i++) {
        spin_delays[i] -= seconds;
        if (spin_delays[i] <= 0) {
            mirrors[i].Rotate();
            mirrors[i].Rotate();
            spin_delays[i] += WAVE_INTERVAL;
        }
    }
}

bool Board::IsComputerTurn() const {
    return computer && !victory && computer->Plays(rules.GetActivePlayer());
}

void Board::Rotate(Cell cell) {
    rules.Rotate(cell);
    mirrors[cell.row*size + cell.col].Rotate();
    acting = true;
}

// Turns the way of the laser into lines to draw
void Board::Fire(int index) {
    const Shot shot = rules.Shoot(index);
    acting = true;

    // A point some sprite pixels from the center of a tile
    auto point = [&](Cell cell, Cell dir, float distance) {
        return Center(cell) + sf::Vector2f(dir.col, dir.row)*(distance*scale);
    };

    const Cell start = rules.GetTurretCell(index);
    const Cell first = Inward(rules.GetPlayers()[rules.GetOwner(index)].side);
    const sf::Vector2f muzzle = point(start, first, TILE_EDGE);

    target = shot.target;
    laser.emplace(turrets[index].GetBeamColor(), scale);
    laser->AddSegment(muzzle, point(start, first, CELL_EDGE));

    for (const ShotStep &step : shot.steps) {
        const Cell cell = step.cell;
        const sf::Vector2f entry = point(cell, step.in, -CELL_EDGE);

        switch (step.kind) {
            case ShotStep::Kind::Through: {
                const bool towards_exit = step.in == rules.GetExit(cell);
                const float hide = towards_exit ? -MIRROR_COVER : -1;
                const float show = towards_exit ? 1 : MIRROR_COVER;
                laser->AddSegment(entry, point(cell, step.in, hide));
                laser->AddSegment(point(cell, step.in, hide), point(cell, step.in, show), false);
                laser->AddSegment(point(cell, step.in, show), point(cell, step.in, CELL_EDGE));
                break;
            }
            case ShotStep::Kind::Turn:
                laser->AddSegment(entry, Center(cell));
                laser->AddSegment(Center(cell), point(cell, step.out, CELL_EDGE));
                break;
            case ShotStep::Kind::Portal: {
                // In again next to the tile on the opposite side
                const Cell opposite{(cell.col + size) % size, (cell.row + size) % size};
                const sf::Vector2f back = point(opposite, step.in, -CELL_EDGE);
                const sf::Vector2f depth = point(cell, step.in, PORTAL_OFFSET - CELL_EDGE) - Center(cell);
                laser->AddSegment(entry, entry + depth);
                laser->AddPortalPair(entry + depth, back - depth);
                laser->AddSegment(back - depth, back);
                break;
            }
            case ShotStep::Kind::Hit:
                laser->AddSegment(entry, Center(cell));
                break;
            case ShotStep::Kind::Bounce:
                laser->AddSegment(entry, point(cell, step.in, BACK_MIRROR));
                laser->Retrace();
                laser->AddSegment(muzzle, Center(start));
                break;
        }
    }
}

bool Board::HandleEvent(const sf::Event &event, sf::Vector2f mouse) {
    // One move per turn, and none after the game is over
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
        press && press->button == sf::Mouse::Button::Left && !acting && !victory && !IsComputerTurn()) {
        for (int i = 0; i < size*size; i++) {
            if (mirrors[i].Contains(mouse))
                Rotate({i % size, i/size});
        }

        for (int i = 0; i < rules.GetTurretCount(); i++) {
            if (rules.GetOwner(i) == rules.GetActivePlayer() && !rules.IsBroken(i)
                && turrets[i].Contains(mouse))
                Fire(i);
        }
    }

    return back_button.Clicked(event, mouse);
}

void Board::Update(float seconds, sf::Vector2f mouse) {
    age += seconds;

    // The clock stands still while a move is being animated
    if (!acting && !victory)
        acting = !rules.RunClock(seconds);

    if (IsComputerTurn()) {
        if (acting) {
            computer->Cancel();     // The time ran out, or the move is being shown
        } else if (const auto move = computer->Update(rules, seconds)) {
            if (move->mirror)
                Rotate(*move->mirror);
            else
                Fire(*move->turret);
        }
    }

    // Out of time: the player's remaining turrets blow up one by one
    if (acting && rules.IsOutOfTime()) {
        break_delay -= seconds;
        for (int i = 0; i < rules.GetTurretCount() && break_delay <= 0; i++) {
            if (rules.GetOwner(i) == rules.GetActivePlayer() && !rules.IsBroken(i)) {
                BreakTurret(i);
                break_delay = CHAIN_SECONDS;
            }
        }
    }

    const sf::Vector2f tile_mouse = acting || victory || IsComputerTurn() ? MOUSE_NOWHERE : mouse;
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds, tile_mouse);
    for (int i = 0; i < static_cast<int>(turrets.size()); i++)
        turrets[i].Update(seconds, tile_mouse, rules.GetOwner(i) == rules.GetActivePlayer());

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
            BreakTurret(*target);
            target.reset();
        }
        if (laser->IsDone())
            laser.reset();
    }

    const bool turning = std::any_of(mirrors.begin(), mirrors.end(),
                                     [](const Mirror &mirror) { return mirror.IsRotating(); });
    if (acting && !turning && !laser && explosions.empty())
        EndTurn();

    if (victory)
        UpdateVictory(seconds);
}

// A pulsing light around the turrets that can be used this turn
void Board::DrawTurretGlow(sf::RenderTarget &target) const {
    const float pulse = 0.5f + 0.5f*std::sin(5*age);

    for (int i = 0; i < static_cast<int>(turrets.size()); i++) {
        sf::Color color = turrets[i].GetBeamColor();
        color.a = static_cast<std::uint8_t>((90 + 130*pulse)*turrets[i].GetPower());

        sf::RectangleShape glow(sf::Vector2f(PITCH, PITCH)*static_cast<float>(scale));
        glow.setOrigin(glow.getSize()/2.0f);
        glow.setPosition(TurretCenter(i));
        glow.setFillColor(color);
        target.draw(glow);
    }
}

// The mirrors behind the turrets, drawn like the bar in the mirror art
void Board::DrawBackMirrors(sf::RenderTarget &target) const {
    const sf::Color stripes[] = {
        COLOR_TEXT, sf::Color(120, 215, 255), sf::Color(120, 120, 245), sf::Color(96, 60, 190)
    };
    const float width = 26;
    const float cap = 2;

    for (int i = 0; i < static_cast<int>(turrets.size()); i++) {
        const Cell inward = Inward(rules.GetPlayers()[rules.GetOwner(i)].side);
        const sf::Vector2f outward(-inward.col, -inward.row);
        const sf::Vector2f along(std::abs(outward.y), std::abs(outward.x));

        // Position and size in sprite pixels: along the mirror, and out from the turret
        auto draw = [&](float x, float y, float w, float h, sf::Color color) {
            const sf::Vector2f thick(std::abs(outward.x), std::abs(outward.y));
            sf::RectangleShape rect((along*w + thick*h)*static_cast<float>(scale));
            rect.setOrigin(rect.getSize()/2.0f);
            rect.setPosition(TurretCenter(i) + (along*x + outward*y)*static_cast<float>(scale));
            rect.setFillColor(color);
            target.draw(rect);
        };

        for (int stripe = 0; stripe < 4; stripe++)
            draw(0, BACK_MIRROR + stripe + 0.5f, width, 1, stripes[stripe]);
        for (const int end : {-1, 1})
            draw(end*(width + cap)/2, BACK_MIRROR + 2, cap, 4, COLOR_PINK);
    }
}

void Board::Draw(sf::RenderTarget &target, sf::Vector2f mouse) const {
    DrawTurretGlow(target);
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

    // The panels sit next to each player's turrets
    const std::vector<Player> &players = rules.GetPlayers();
    for (int player = 0; player < static_cast<int>(players.size()); player++) {
        std::vector<bool> alive;
        for (int i = player*size; i < (player + 1)*size; i++)
            alive.push_back(!rules.IsBroken(i));

        const Side side = players[player].side;
        const float left = side == Side::Left ? 12 : WINDOW_WIDTH - PANEL_WIDTH - 12;
        const float top = side == Side::Top ? 24
                        : side == Side::Bottom ? WINDOW_HEIGHT - PANEL_HEIGHT - 24
                        : (WINDOW_HEIGHT - PANEL_HEIGHT)/2;
        DrawPlayerPanel(target, {left, top}, players[player], alive,
                        player == rules.GetActivePlayer() && !victory, age);
    }

    if (victory)
        victory->Draw(target);

    back_button.Draw(target, mouse);
}
