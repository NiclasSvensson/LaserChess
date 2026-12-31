#ifndef POSITION
#define POSITION

#include <array>
#include <cstdint>
#include <vector>
#include "rules.h"

const int MAX_SIZE = 6;
const int MAX_PLAYERS = 4;

// A move is one number: 0 to size*size-1 turns that mirror (row by row), and
// size*size + n fires turret n of the player whose turn it is.

// The same rules as in Rules, but without names, clocks and animation steps.
// It is small and quick to copy, since the computer player tries out a huge
// number of moves. training/test_rules.cpp checks that the two always agree.
class Position {
    private:
        std::int8_t size;
        std::int8_t player_count;
        std::int8_t active;
        std::int8_t left;                       // Players still in the game
        std::array<std::int8_t, MAX_SIZE*MAX_SIZE> turns;
        std::array<std::uint8_t, MAX_PLAYERS> working;  // One bit per working turret

    public:
        // Which tiles a laser passes, and the turret it breaks
        struct Path {
            std::array<Cell, 4*MAX_SIZE*MAX_SIZE> cells;
            int length = 0;
            int target = -1;                    // -1 if the laser burns out
        };

        Position(int size, int player_count);
        explicit Position(const Rules &rules);

        int GetSize() const { return size; }
        int GetPlayerCount() const { return player_count; }
        int GetActivePlayer() const { return active; }     // The winner when the game is over
        bool IsOver() const { return left == 1; }
        int GetTurns(int mirror) const { return turns[mirror]; }
        bool IsWorking(int turret) const { return working[turret/size] >> (turret % size) & 1; }
        Side GetSide(int player) const;
        Cell GetTurretCell(int turret) const;

        int GetMoveCount() const { return size*size + size; }
        bool IsLegal(int move) const;
        std::vector<int> GetLegalMoves() const;
        void Play(int move);
        void Break(int turret);

        // Turret that breaks, or -1. "path" is filled in if it is given.
        int Shoot(int turret, Path* path = nullptr) const;
};

#endif
