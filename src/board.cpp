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

Board::Board(int size, int minutes, int player_count, const Resource &resource)
    : resource(resource),
      size(size),
      // Room for the mirrors plus one row of turrets on each side. The scale is
      // a whole number, which keeps every sprite pixel equally big.
      scale(BOARD_AREA/((size + 2)*PITCH - TILE_ART_GAP)),
      active_player(0),
      acting(false),
      break_delay(0),
      age(0),
      back_button({{12, WINDOW_HEIGHT - 84}, {208, 64}}, "GO BACK")
{
    // The turn goes clockwise around the board
    const float seconds = 60.0f*minutes;
    players.push_back({"RED", COLOR_BEAM_RED, Side::Top, seconds});
    if (player_count == 4)
        players.push_back({"GREEN", COLOR_BEAM_GREEN, Side::Right, seconds});
    players.push_back({"BLUE", COLOR_BEAM_BLUE, Side::Bottom, seconds});
    if (player_count == 4)
        players.push_back({"YELLOW", COLOR_BEAM_YELLOW, Side::Left, seconds});

    // The board has to look the same from every player's side to be fair, since
    // the mirrors only turn clockwise. With two players the exits point right in
    // the top half and left in the bottom half. With four players each quarter
    // points to the next one, clockwise.
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const bool top = row < size/2;
            const bool left = col < size/2;
            int turns = top ? 0 : 2;
            if (player_count == 4 && top != left)
                turns++;
            mirrors.emplace_back(resource.Mirror(), Center(row, col), scale, turns);
        }
    }

    for (const Player &player : players) {
        const sf::Texture* texture = nullptr;
        const sf::Texture* broken = nullptr;
        float degrees = 0;      // The turret art points up

        switch (player.side) {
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

        for (int i = 0; i < size; i++) {
            const sf::Vector2i cell = TurretCell(player.side, i);
            turrets.emplace_back(*texture, *broken, player.color, Center(cell.y, cell.x), scale, degrees);
        }
    }
}

int Board::GetSize() const {
    return size;
}

Side Board::GetActiveSide() const {
    return players[active_player].side;
}

sf::Vector2f Board::Center(int row, int col) const {
    return {
        WINDOW_WIDTH/2.0f + (col - (size - 1)/2.0f)*PITCH*scale,
        WINDOW_HEIGHT/2.0f + (row - (size - 1)/2.0f)*PITCH*scale
    };
}

sf::Vector2i Board::TurretCell(Side side, int number) const {
    switch (side) {
        case Side::Top: return {number, -1};
        case Side::Right: return {size, number};
        case Side::Bottom: return {number, size};
        default: return {-1, number};
    }
}

std::optional<int> Board::FindTurret(int row, int col) const {
    for (int i = 0; i < static_cast<int>(turrets.size()); i++) {
        if (TurretCell(players[Owner(i)].side, i % size) == sf::Vector2i(col, row))
            return i;
    }
    return std::nullopt;
}

int Board::Owner(int turret) const {
    return turret/size;
}

sf::Vector2f Board::TurretCenter(int index) const {
    const sf::Vector2i cell = TurretCell(players[Owner(index)].side, index % size);
    return Center(cell.y, cell.x);
}

int Board::CountTurrets(int player) const {
    int count = 0;
    for (int i = player*size; i < (player + 1)*size; i++)
        count += turrets[i].IsBroken() ? 0 : 1;
    return count;
}

void Board::BreakTurret(int index) {
    turrets[index].Break();
    explosions.emplace_back(resource.Explosion(), TurretCenter(index), scale);
}

void Board::NextPlayer() {
    do {
        active_player = (active_player + 1) % static_cast<int>(players.size());
    } while (players[active_player].out);
}

void Board::EndTurn() {
    acting = false;

    // A player can also lose by shooting their own last turret
    int loser = -1;
    int left = 0;
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (!players[i].out && CountTurrets(i) == 0) {
            players[i].out = true;
            loser = i;
        }
        left += players[i].out ? 0 : 1;
    }

    NextPlayer();
    if (left > 1)
        return;

    // Only one player left, and that is who NextPlayer found
    if (players.size() > 2)
        Win(active_player, "LAST PLAYER STANDING");
    else if (players[loser].seconds_left <= 0)
        Win(active_player, players[loser].name + " RAN OUT OF TIME");
    else
        Win(active_player, "ALL " + players[loser].name + " TURRETS DESTROYED");
}

void Board::Win(int winner, const std::string &reason) {
    const sf::Vector2i inward = Inward(players[winner].side);

    std::vector<sf::Vector2f> launchers;
    for (int i = winner*size; i < (winner + 1)*size; i++) {
        if (!turrets[i].IsBroken())
            launchers.push_back(TurretCenter(i));
    }
    victory.emplace(players[winner].name + " WINS!", reason, players[winner].color,
                    launchers, sf::Vector2f(inward));

    // The mirrors spin in a wave that starts at the winner's side
    const float middle = (size - 1)/2.0f;
    spin_delays.clear();
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const float x = col - middle;
            const float y = row - middle;
            const float away = middle + x*inward.x + y*inward.y;
            const float from_middle = std::abs(x*inward.y + y*inward.x);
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

// Works out the whole path of the laser and what it hits
void Board::Fire(int index) {
    const Side side = players[Owner(index)].side;
    const sf::Vector2i start = TurretCell(side, index % size);
    int row = start.y;
    int col = start.x;
    sf::Vector2i dir = Inward(side);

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

        const bool outside = row < 0 || row >= size || col < 0 || col >= size;
        const std::optional<int> hit = outside ? FindTurret(row, col) : std::nullopt;

        // No turret there: out through one side and in through the other
        if (outside && !hit) {
            const sf::Vector2f exit = point(dir, -CELL_EDGE);
            col = (col + size) % size;
            const sf::Vector2f entry = point(dir, -CELL_EDGE);
            const sf::Vector2f depth = sf::Vector2f(dir)*((PORTAL_OFFSET - CELL_EDGE)*scale);

            laser->AddSegment(exit, exit + depth);
            laser->AddPortalPair(exit + depth, entry - depth);
            laser->AddSegment(entry - depth, entry);
        }

        if (hit) {
            if (turrets[*hit].IsBroken()) {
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

        for (int i = active_player*size; i < (active_player + 1)*size; i++) {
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
        acting = seconds_left <= 0;
    }

    // Out of time: the player's remaining turrets blow up one by one
    if (acting && players[active_player].seconds_left <= 0) {
        break_delay -= seconds;
        for (int i = active_player*size; i < (active_player + 1)*size && break_delay <= 0; i++) {
            if (!turrets[i].IsBroken()) {
                BreakTurret(i);
                break_delay = CHAIN_SECONDS;
            }
        }
    }

    const sf::Vector2f tile_mouse = acting || victory ? MOUSE_NOWHERE : mouse;
    for (Mirror &mirror : mirrors)
        mirror.Update(seconds, tile_mouse);
    for (int i = 0; i < static_cast<int>(turrets.size()); i++)
        turrets[i].Update(seconds, tile_mouse, Owner(i) == active_player);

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
        const sf::Vector2f outward = -sf::Vector2f(Inward(players[Owner(i)].side));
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
    for (int player = 0; player < static_cast<int>(players.size()); player++) {
        std::vector<bool> alive;
        for (int i = player*size; i < (player + 1)*size; i++)
            alive.push_back(!turrets[i].IsBroken());

        const Side side = players[player].side;
        const float left = side == Side::Left ? 12 : WINDOW_WIDTH - PANEL_WIDTH - 12;
        const float top = side == Side::Top ? 24
                        : side == Side::Bottom ? WINDOW_HEIGHT - PANEL_HEIGHT - 24
                        : (WINDOW_HEIGHT - PANEL_HEIGHT)/2;
        DrawPlayerPanel(target, {left, top}, players[player], alive,
                        player == active_player && !victory, age);
    }

    if (victory)
        victory->Draw(target);

    back_button.Draw(target, mouse);
}
