#ifndef GAMEPOOL
#define GAMEPOOL

#include <cstdint>
#include <random>
#include <vector>
#include "planes.h"
#include "position.h"
#include "search.h"

// Plays many games at the same time, so that the graphics card can evaluate a
// position from each of them in one go:
//
//   Collect()   every game searches until it needs the network
//   (Python runs the network on all those positions)
//   Feed()      the games get the answers
//
// It is used both for self-play and for matches between two networks.

// Evaluators: 0 and up are networks. The bot is the same search, but it simply
// counts turrets instead of asking a network.
const int BOT = -1;

struct PoolSettings {
    int size = 4;
    int players = 2;
    int games = 256;                // At the same time
    int simulations = 100;          // Per move
    int quick_simulations = 20;     // For moves that are not used for training
    float full_share = 1;           // How many of the moves get a full search
    int bot_simulations = 200;
    float bot_mistakes = 0.2f;      // How many of the bot's moves are random
    float varied_starts = 0.6f;     // How many games start with scrambled mirrors
                                    // and some broken turrets. Careful players
                                    // hardly ever lose a turret from the normal
                                    // start, so there is little to learn from it.
    bool training = true;           // Adds noise, saves samples and starts new games.
                                    // Otherwise every game is played once.
    int random_moves = 4;           // At most this many random turns in a normal start
    int warm_moves = 10;            // Moves picked at random by the search result
    int max_moves = 120;            // Then it is a draw, but see MakeMove
    std::vector<int> evaluators;    // One per player. Every other game they switch
                                    // places. Empty: network 0 plays for everybody.
    std::uint32_t seed = 1;
};

struct FinishedGame {
    int size;
    int winner;                     // Player, or -1 for a draw
    float score;                    // For network 0: 1 if it won, and its share of
                                    // the working turrets if the game is unfinished
    Position start;
    std::vector<int> moves;
    std::vector<float> values;      // Expected result for the player to move
};

class GamePool {
    private:
        struct Sample {
            std::vector<std::uint8_t> features;
            std::vector<float> policy;      // One per grid cell
            Values result;
            int player;
            int move_number;
        };

        struct Game {
            Position start;
            Position position;
            Search search;
            std::mt19937 random;
            std::vector<int> evaluators;
            std::vector<int> moves;
            std::vector<float> values;
            std::vector<Sample> samples;
            int target = 0;                 // Simulations for the current move
            bool full = true;
            Values result{};                // Once it is finished
            bool waiting = false;
            bool finished = false;
        };

        PoolSettings settings;
        std::vector<Game> games;
        std::vector<int> waiting;           // Games that wait for an answer
        std::vector<Sample> samples;
        std::vector<FinishedGame> results;

        void Start(Game &game, int number);
        void PrepareMove(Game &game);
        void Answer(Game &game, const float* priors, const Values &values);
        void Advance(Game &game);
        void MakeMove(Game &game);

    public:
        explicit GamePool(const PoolSettings &settings);
        const PoolSettings& GetSettings() const { return settings; }
        int GetCells() const { return GridCells(settings.size, settings.players); }
        int GetPlanes() const { return PlaneCount(settings.players); }

        // Returns how many positions are waiting. 0 means that all games are done.
        int Collect();
        void WriteWaiting(std::uint8_t* features, std::int32_t* evaluators) const;
        // "policy" has one probability per grid cell, and "values" one per
        // player counted from the active one
        void Feed(const float* policy, const float* values);

        int CountWaiting() const { return static_cast<int>(waiting.size()); }
        int CountSamples() const { return static_cast<int>(samples.size()); }
        void TakeSamples(std::uint8_t* features, float* policy, float* values);
        std::vector<FinishedGame> TakeResults();
};

#endif
