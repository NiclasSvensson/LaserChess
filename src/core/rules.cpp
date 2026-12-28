#include <algorithm>
#include <set>
#include <tuple>
#include "rules.h"

Cell Inward(Side side) {
    switch (side) {
        case Side::Top: return {0, 1};
        case Side::Right: return {-1, 0};
        case Side::Bottom: return {0, -1};
        default: return {1, 0};
    }
}

Rules::Rules(int size, int minutes, int player_count)
    : size(size), active_player(0), game_over(false)
{
    // The turn goes clockwise around the board
    const float seconds = 60.0f*minutes;
    players.push_back({"RED", Side::Top, seconds});
    if (player_count == 4)
        players.push_back({"GREEN", Side::Right, seconds});
    players.push_back({"BLUE", Side::Bottom, seconds});
    if (player_count == 4)
        players.push_back({"YELLOW", Side::Left, seconds});

    broken.assign(players.size()*size, false);

    // The board has to look the same from every player's side to be fair, since
    // the mirrors only turn clockwise. With two players the exits point right in
    // the top half and left in the bottom half. With four players each quarter
    // points to the next one, clockwise.
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            const bool top = row < size/2;
            const bool left = col < size/2;
            const int extra = player_count == 4 && top != left ? 1 : 0;
            turns.push_back((top ? 0 : 2) + extra);
        }
    }
}

int Rules::GetSize() const { return size; }
const std::vector<Player>& Rules::GetPlayers() const { return players; }
int Rules::GetActivePlayer() const { return active_player; }
bool Rules::IsOver() const { return game_over; }
const std::string& Rules::GetWinReason() const { return win_reason; }

int Rules::GetTurns(Cell cell) const {
    return turns[cell.row*size + cell.col];
}

Cell Rules::GetExit(Cell cell) const {
    const Cell exits[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    return exits[GetTurns(cell)];
}

int Rules::GetTurretCount() const {
    return static_cast<int>(broken.size());
}

int Rules::GetOwner(int turret) const {
    return turret/size;
}

Cell Rules::GetTurretCell(int turret) const {
    const int number = turret % size;
    switch (players[GetOwner(turret)].side) {
        case Side::Top: return {number, -1};
        case Side::Right: return {size, number};
        case Side::Bottom: return {number, size};
        default: return {-1, number};
    }
}

std::optional<int> Rules::FindTurret(Cell cell) const {
    for (int i = 0; i < GetTurretCount(); i++) {
        if (GetTurretCell(i) == cell)
            return i;
    }
    return std::nullopt;
}

bool Rules::IsBroken(int turret) const {
    return broken[turret];
}

int Rules::CountTurrets(int player) const {
    int count = 0;
    for (int i = player*size; i < (player + 1)*size; i++)
        count += broken[i] ? 0 : 1;
    return count;
}

bool Rules::RunClock(float seconds) {
    float &left = players[active_player].seconds_left;
    left = std::max(0.0f, left - seconds);
    return left > 0;
}

bool Rules::IsOutOfTime() const {
    return players[active_player].seconds_left <= 0;
}

void Rules::Rotate(Cell cell) {
    int &mirror = turns[cell.row*size + cell.col];
    mirror = (mirror + 1) % 4;
}

Shot Rules::Shoot(int turret) const {
    Shot shot;
    shot.shooter = turret;

    Cell cell = GetTurretCell(turret);
    Cell dir = Inward(players[GetOwner(turret)].side);
    std::set<std::tuple<int, int, int, int>> visited;

    while (true) {
        cell = cell + dir;

        if (cell.row < 0 || cell.row >= size || cell.col < 0 || cell.col >= size) {
            const std::optional<int> hit = FindTurret(cell);

            if (!hit) {
                // Nobody there: in again through the opposite side
                shot.steps.push_back({ShotStep::Kind::Portal, cell, dir, dir});
                cell.col = (cell.col + size) % size;
                cell.row = (cell.row + size) % size;
            } else if (broken[*hit]) {
                shot.steps.push_back({ShotStep::Kind::Bounce, cell, dir, -dir});
                shot.target = turret;
                return shot;
            } else {
                shot.steps.push_back({ShotStep::Kind::Hit, cell, dir, dir});
                shot.target = hit;
                return shot;
            }
        }

        // Same tile and direction as before: the laser is stuck in a loop and
        // would go on forever, so let it burn out without hitting anything
        if (!visited.insert({cell.col, cell.row, dir.col, dir.row}).second)
            return shot;

        // A laser along the tunnel goes straight through, and a laser from
        // either of the other two sides is sent out through the exit
        const Cell exit = GetExit(cell);
        if (dir == exit || dir == -exit) {
            shot.steps.push_back({ShotStep::Kind::Through, cell, dir, dir});
        } else {
            shot.steps.push_back({ShotStep::Kind::Turn, cell, dir, exit});
            dir = exit;
        }
    }
}

void Rules::Break(int turret) {
    broken[turret] = true;
}

void Rules::NextPlayer() {
    do {
        active_player = (active_player + 1) % static_cast<int>(players.size());
    } while (players[active_player].out);
}

void Rules::EndTurn() {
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
    game_over = true;
    if (players.size() > 2)
        win_reason = "LAST PLAYER STANDING";
    else if (players[loser].seconds_left <= 0)
        win_reason = players[loser].name + " RAN OUT OF TIME";
    else
        win_reason = "ALL " + players[loser].name + " TURRETS DESTROYED";
}
