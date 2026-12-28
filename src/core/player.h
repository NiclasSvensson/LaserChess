#ifndef PLAYER
#define PLAYER

#include <string>

// The side of the board where a player has their turrets
enum class Side { Top, Right, Bottom, Left };

struct Player {
    std::string name;
    Side side;
    float seconds_left;
    bool out = false;           // Has lost, and is skipped from now on
};

#endif
