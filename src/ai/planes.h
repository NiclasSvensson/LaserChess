#ifndef PLANES
#define PLANES

#include <cstdint>
#include "position.h"

// How a position is shown to the neural network: a stack of grids ("planes")
// with one number per tile, turned so that the active player sits at the bottom.
// Because of that, the network only has to learn to play from one side.
//
// The grid is the board plus the rows of turrets around it. With two players
// there are only turrets above and below, so the grid has no extra columns, and
// its left and right edges are connected just like the portals.
//
// Planes, with P players counted from the active one in turn order:
//   4      the direction of the exit, one plane each
//   1      mirror tiles
//   P + P  working turrets, broken turrets
//   P      how many of the player's lasers pass the tile
//   P      turrets that the player can break
//   3      turrets whose laser breaks one of their own, somebody else's, nothing

inline int GridRows(int size) { return size + 2; }
inline int GridCols(int size, int players) { return players == 2 ? size : size + 2; }
inline int GridCells(int size, int players) { return GridRows(size)*GridCols(size, players); }
inline int PlaneCount(int players) { return 8 + 4*players; }

const int PLANE_MIRROR = 4;
const int PLANE_OWN_WORKING = 5;
const int MAX_PLANES = 8 + 4*MAX_PLAYERS;
const int MAX_CELLS = (MAX_SIZE + 2)*(MAX_SIZE + 2);

// Where a move is found in the grid
int GridIndex(const Position &position, int move);

// Fills in PlaneCount*GridCells numbers, one plane after the other, row by row
void WriteFeatures(const Position &position, std::uint8_t* out);

#endif
