#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>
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

Board::Board(int size, int minutes, const Resource &resource)
    : resource(resource),
      size(size),
      // Room for the mirrors plus one row of turrets on each side. The scale is
      // a whole number, which keeps every sprite pixel equally big.
      scale(BOARD_AREA/((size + 2)*PITCH - TILE_ART_GAP)),
      players({{
          {"RED", COLOR_BEAM_RED, 60.0f*minutes},
          {"BLUE", COLOR_BEAM_BLUE, 60.0f*minutes}
      }}),
      active_player(0),
      acting(false),
      break_delay(0),
      age(0),
      back_button({{12, WINDOW_HEIGHT - 84}, {208, 64}}, "GO BACK")
{
    // The top half starts with exits to the right and the bottom half to the
    // left. Both players then see the same board from their own side, which is
    // needed for a fair game since the mirrors only turn clockwise.
    for (int row = 0; row < size; row++) {
        const int turns = row < size/2 ? 0 : 2;
        for (int col = 0; col < size; col++)
            mirrors.emplace_back(resource.Mirror(), Center(row, col), scale, turns);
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

int Board::GetActivePlayer() const {
    return active_player;
}

sf::Vector2f Board::Center(int row, int col) const {
    return {
        WINDOW_WIDTH/2.0f + (col - (size - 1)/2.0f)*PITCH*scale,
        WINDOW_HEIGHT/2.0f + (row - (size - 1)/2.0f)*PITCH*scale
    };
}

sf::Vector2f Board::TurretCenter(int index) const {
    return Center(index % 2 == 0 ? -1 : size, index/2);
}

int Board::CountTurrets(int player) const {
    int count = 0;
    for (int i = player; i < 2*size; i += 2)
        count += turrets[i].IsBroken() ? 0 : 1;
    return count;
}

void Board::BreakTurret(int index) {
    turrets[index].Break();
    explosions.emplace_back(resource.Explosion(), TurretCenter(index), scale);
}

void Board::EndTurn() {
    acting = false;

    // A player can also lose by shooting their own last turret
    for (int player = 0; player < 2; player++) {
        if (CountTurrets(player) == 0) {
            Win(1 - player, "ALL " + players[player].name + " TURRETS DESTROYED");
            return;
        }
    }

    active_player = 1 - active_player;
}

void Board::Win(int winner, const std::string &reason) {
    active_player = winner;

    std::vector<sf::Vector2f> launchers;
    for (int i = winner; i < 2*size; i += 2) {
        if (!turrets[i].IsBroken())
            launchers.push_back(TurretCenter(i));
    }

    // Leave time for the loser's remaining turrets to blow up first
    const int remaining = CountTurrets(1 - winner);
    const float delay = remaining > 0 ? remaining*CHAIN_SECONDS + 0.4f : 0.0f;
    victory.emplace(players[winner].name + " WINS!", reason, players[winner].color,
                    launchers, winner == 0 ? 1.0f : -1.0f, delay);

    // The mirrors spin in a wave that starts at the winner's side
    spin_delays.clear();
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const float rows_away = winner == 0 ? row : size - 1 - row;
            const float from_middle = std::abs(col - (size - 1)/2.0f);
            spin_delays.push_back((rows_away + 0.5f*from_middle)*WAVE_SECONDS);
        }
    }
}

void Board::UpdateVictory(float seconds) {
    victory->Update(seconds);

    break_delay -= seconds;
    for (int i = 1 - active_player; i < 2*size && break_delay <= 0; i += 2) {
        if (!turrets[i].IsBroken()) {
            BreakTurret(i);
            break_delay = CHAIN_SECONDS;
        }
    }

    if (!victory->HasStarted())
        return;

    for (std::size_t i = 0; i < mirrors.size(); i++) {
        spin_delays[i] -= seconds;
        if (spin_delays[i] <= 0) {
            mirrors[i].Rotate();
            mirrors[i].Rotate();
            spin_delays[i] += WAVE_INTERVAL;
        }
    }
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
            const bool towards_exit = dir == mirror.GetExit();
            const float hide = towards_exit ? -MIRROR_COVER : -1;
            const float show = towards_exit ? 1 : MIRROR_COVER;
            laser->AddSegment(point(dir, -CELL_EDGE), point(dir, hide));
            laser->AddSegment(point(dir, hide), point(dir, show), false);
            laser->AddSegment(point(dir, show), point(dir, CELL_EDGE));
        } else {
            laser->AddSegment(point(dir, -CELL_EDGE), Center(row, col));
            dir = mirror.GetExit();
            laser->AddSegment(Center(row, col), point(dir, CELL_EDGE));
        }
    }
}

bool Board::HandleEvent(const sf::Event &event, sf::Vector2f mouse) {
    // One move per turn, and none after the game is over
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
        press && press->button == sf::Mouse::Button::Left && !acting && !victory) {
        for (Mirror &mirror : mirrors) {
            if (mirror.Contains(mouse)) {
                mirror.Rotate();
                acting = true;
            }
        }

        for (int i = active_player; i < 2*size; i += 2) {
            if (turrets[i].Contains(mouse) && !turrets[i].IsBroken()) {
                Fire(i);
                acting = true;
            }
        }
    }

    return back_button.Clicked(event, mouse);
}

void Board::Update(float seconds, sf::Vector2f mouse) {
    age += seconds;

    // The clock stands still while a move is being animated
    if (!acting && !victory) {
        float &seconds_left = players[active_player].seconds_left;
        seconds_left = std::max(0.0f, seconds_left - seconds);
        if (seconds_left <= 0)
            Win(1 - active_player, players[active_player].name + " RAN OUT OF TIME");
    }

    const sf::Vector2f tile_mouse = acting || victory ? MOUSE_NOWHERE : mouse;
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds, tile_mouse);
    for (int i = 0; i < 2*size; i++)
        turrets[i].Update(seconds, tile_mouse, i % 2 == active_player);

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

    for (int i = 0; i < 2*size; i++) {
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
    for (int player = 0; player < 2; player++) {
        std::vector<bool> alive;
        for (int i = player; i < 2*size; i += 2)
            alive.push_back(!turrets[i].IsBroken());

        const float left = WINDOW_WIDTH - PANEL_WIDTH - 16;
        const float top = player == 0 ? 24 : WINDOW_HEIGHT - PANEL_HEIGHT - 24;
        DrawPlayerPanel(target, {left, top}, players[player], alive,
                        player == active_player && !victory, age);
    }

    if (victory)
        victory->Draw(target);

    back_button.Draw(target, mouse);
}
