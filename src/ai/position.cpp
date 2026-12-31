#include <bitset>
#include "position.h"

Position::Position(int size, int player_count) : Position(Rules(size, 1, player_count)) {}

Position::Position(const Rules &rules)
    : size(rules.GetSize()), player_count(rules.GetPlayers().size()),
      active(rules.GetActivePlayer()), left(0), turns{}, working{}
{
    for (int i = 0; i < size*size; i++)
        turns[i] = rules.GetTurns({i % size, i/size});
    for (int i = 0; i < rules.GetTurretCount(); i++) {
        if (!rules.IsBroken(i))
            working[i/size] |= 1 << (i % size);
    }
    for (int player = 0; player < player_count; player++)
        left += working[player] ? 1 : 0;
}

Side Position::GetSide(int player) const {
    // In the order of the turns, clockwise around the board
    return static_cast<Side>(player_count == 2 ? 2*player : player);
}

Cell Position::GetTurretCell(int turret) const {
    const int number = turret % size;
    switch (GetSide(turret/size)) {
        case Side::Top: return {number, -1};
        case Side::Right: return {size, number};
        case Side::Bottom: return {number, size};
        default: return {-1, number};
    }
}

bool Position::IsLegal(int move) const {
    if (move < 0 || move >= GetMoveCount())
        return false;
    return move < size*size || IsWorking(active*size + move - size*size);
}

std::vector<int> Position::GetLegalMoves() const {
    std::vector<int> moves;
    for (int move = 0; move < GetMoveCount(); move++) {
        if (IsLegal(move))
            moves.push_back(move);
    }
    return moves;
}

int Position::Shoot(int turret, Path* path) const {
    static const Cell EXITS[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

    Cell cell = GetTurretCell(turret);
    // Directions are numbered like the exits, and 2 more is the opposite way
    int dir = (static_cast<int>(GetSide(turret/size)) + 1) % 4;
    std::bitset<4*MAX_SIZE*MAX_SIZE> visited;

    while (true) {
        cell = cell + EXITS[dir];

        if (cell.row < 0 || cell.row >= size || cell.col < 0 || cell.col >= size) {
            int hit = -1;
            if (cell.row < 0)
                hit = cell.col;
            else if (cell.row >= size)
                hit = (player_count == 2 ? 1 : 2)*size + cell.col;
            else if (player_count == 4)
                hit = (cell.col < 0 ? 3 : 1)*size + cell.row;

            if (hit >= 0) {
                // A broken turret sends the laser back to where it came from
                const int target = IsWorking(hit) ? hit : turret;
                if (path)
                    path->target = target;
                return target;
            }
            cell.col = (cell.col + size) % size;
        }

        const int index = cell.row*size + cell.col;
        if (visited[4*index + dir])
            return -1;
        visited[4*index + dir] = true;
        if (path)
            path->cells[path->length++] = cell;

        // Straight through along the tunnel, otherwise out through the exit
        if ((turns[index] - dir) % 2 != 0)
            dir = turns[index];
    }
}

void Position::Break(int turret) {
    if (!IsWorking(turret))
        return;
    working[turret/size] &= ~(1 << (turret % size));
    if (!working[turret/size])
        left--;
}

void Position::Play(int move) {
    if (move < size*size) {
        turns[move] = (turns[move] + 1) % 4;
    } else {
        const int target = Shoot(active*size + move - size*size);
        if (target >= 0)
            Break(target);
    }

    do {
        active = (active + 1) % player_count;
    } while (!working[active]);
}
