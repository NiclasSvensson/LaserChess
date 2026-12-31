#ifndef COMPUTERPLAYER
#define COMPUTERPLAYER

#include <atomic>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include "network.h"
#include "rules.h"

enum class Difficulty { Off, Easy, Medium, Hard };

// Text for the menu
std::string DifficultyName(Difficulty difficulty);

// Plays for everybody except the first player. It thinks in the background, so
// the animations keep running.
class ComputerPlayer {
    public:
        // One of these is set
        struct Move {
            std::optional<Cell> mirror;
            std::optional<int> turret;
        };

        ComputerPlayer(std::shared_ptr<const Network> network, Difficulty difficulty);
        ~ComputerPlayer();
        ComputerPlayer(const ComputerPlayer&) = delete;
        ComputerPlayer& operator=(const ComputerPlayer&) = delete;

        bool Plays(int player) const { return player != 0; }

        // Call this every frame while it is the computer's turn. Starts thinking
        // the first time and returns the move when it is ready.
        std::optional<Move> Update(const Rules &rules, float seconds);
        // Forgets the current move, for example when the time is out
        void Cancel();

    private:
        std::shared_ptr<const Network> network;
        Difficulty difficulty;
        std::mt19937 random;
        std::thread thread;
        std::atomic<bool> stop;
        std::atomic<bool> done;
        int move;                       // Written by the thread before "done" is set
        float waited;

        void Think(Position position, float time_limit);
};

// The network for this number of players, or null if it has not been trained
std::shared_ptr<const Network> LoadNetwork(const std::string &asset_dir, int players);

#endif
