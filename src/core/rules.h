#ifndef RULES
#define RULES

#include <array>
#include <optional>
#include <string>
#include <vector>
#include "player.h"

// Choices in the menu
const std::array<int, 4> BOARD_SIZES = {4, 6, 8, 10};
const std::array<int, 5> PLAYER_MINUTES = {2, 4, 6, 8, 10};
const std::array<int, 2> PLAYER_COUNTS = {2, 4};

// A tile on the board or one step between tiles. Columns grow to the right and
// rows grow downwards. Column and row 0 to size-1 are mirrors, and -1 and size
// are just outside, where the turrets are.
struct Cell {
    int col;
    int row;
};

inline bool operator==(Cell a, Cell b) { return a.col == b.col && a.row == b.row; }
inline bool operator!=(Cell a, Cell b) { return !(a == b); }
inline Cell operator+(Cell a, Cell b) { return {a.col + b.col, a.row + b.row}; }
inline Cell operator-(Cell a) { return {-a.col, -a.row}; }

// One step from the given side towards the middle of the board
Cell Inward(Side side);

// One tile on the way of a laser
struct ShotStep {
    enum class Kind {
        Through,    // Straight through a mirror tile
        Turn,       // Turned by a mirror, from direction "in" to direction "out"
        Portal,     // Out of the board. The next step is on the opposite side.
        Hit,        // Ends at a working turret
        Bounce      // Hits the mirror behind a broken turret and goes all the
                    // way back to the shooter
    };

    Kind kind;
    Cell cell;
    Cell in;
    Cell out;
};

struct Shot {
    int shooter;
    std::vector<ShotStep> steps;
    std::optional<int> target;      // Turret that breaks. Empty if the laser got
                                    // stuck in a loop and burned out.
};

// The rules of the game, without any graphics. Each player has turrets along
// one side of the board. A turn is one rotated mirror or one shot, and the last
// player with working turrets wins. With two players the empty sides are
// connected by portals.
//
// The graphics call Rotate or Shoot, play the animation, call Break when a
// turret is hit, and finally EndTurn.
class Rules {
    private:
        int size;
        std::vector<int> turns;         // Quarter turns clockwise per mirror, row by row
        std::vector<bool> broken;       // All turrets of the first player, then the next
        std::vector<Player> players;    // In turn order
        int active_player;
        bool game_over;
        std::string win_reason;

        void NextPlayer();

    public:
        Rules(int size, int minutes, int player_count);

        int GetSize() const;
        const std::vector<Player>& GetPlayers() const;
        int GetActivePlayer() const;            // The winner when the game is over
        bool IsOver() const;
        const std::string& GetWinReason() const;

        // Turns 0 means that the exit of the mirror points right
        int GetTurns(Cell cell) const;
        Cell GetExit(Cell cell) const;

        int GetTurretCount() const;
        int GetOwner(int turret) const;
        Cell GetTurretCell(int turret) const;
        std::optional<int> FindTurret(Cell cell) const;
        bool IsBroken(int turret) const;
        int CountTurrets(int player) const;     // Only the working ones

        // Runs the active player's clock. Returns false when the time is out,
        // and then that player's turrets should be broken before EndTurn.
        bool RunClock(float seconds);
        bool IsOutOfTime() const;

        void Rotate(Cell cell);
        // Works out where a laser goes. Nothing breaks until Break is called.
        Shot Shoot(int turret) const;
        void Break(int turret);
        void EndTurn();
};

#endif
