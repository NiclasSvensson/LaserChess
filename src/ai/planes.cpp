#include <algorithm>
#include "planes.h"

// Quarter turns clockwise that put the active player at the bottom
static int Turned(const Position &position) {
    return (static_cast<int>(Side::Bottom) - static_cast<int>(position.GetSide(position.GetActivePlayer())) + 4) % 4;
}

static int GridIndex(const Position &position, Cell cell, int turned) {
    const int size = position.GetSize();
    for (int i = 0; i < turned; i++)
        cell = {size - 1 - cell.row, cell.col};

    const int cols = GridCols(size, position.GetPlayerCount());
    return (cell.row + 1)*cols + cell.col + (cols - size)/2;
}

int GridIndex(const Position &position, int move) {
    const int size = position.GetSize();
    const Cell cell = move < size*size
        ? Cell{move % size, move/size}
        : position.GetTurretCell(position.GetActivePlayer()*size + move - size*size);
    return GridIndex(position, cell, Turned(position));
}

void WriteFeatures(const Position &position, std::uint8_t* out) {
    const int size = position.GetSize();
    const int players = position.GetPlayerCount();
    const int cells = GridCells(size, players);
    const int turned = Turned(position);
    std::fill(out, out + PlaneCount(players)*cells, 0);

    const int broken = PLANE_OWN_WORKING + players;
    const int paths = broken + players;
    const int threatened = paths + players;
    const int outcome = threatened + players;

    for (int i = 0; i < size*size; i++) {
        const int index = GridIndex(position, Cell{i % size, i/size}, turned);
        out[(position.GetTurns(i) + turned) % 4*cells + index] = 1;
        out[PLANE_MIRROR*cells + index] = 1;
    }

    for (int turret = 0; turret < players*size; turret++) {
        const int owner = turret/size;
        const int player = (owner - position.GetActivePlayer() + players) % players;
        const int index = GridIndex(position, position.GetTurretCell(turret), turned);
        if (!position.IsWorking(turret)) {
            out[(broken + player)*cells + index] = 1;
            continue;
        }
        out[(PLANE_OWN_WORKING + player)*cells + index] = 1;

        Position::Path path;
        const int target = position.Shoot(turret, &path);
        for (int i = 0; i < path.length; i++)
            out[(paths + player)*cells + GridIndex(position, path.cells[i], turned)]++;

        if (target >= 0)
            out[(threatened + player)*cells + GridIndex(position, position.GetTurretCell(target), turned)] = 1;
        const int result = target < 0 ? 2 : target/size == owner ? 0 : 1;
        out[(outcome + result)*cells + index] = 1;
    }
}
