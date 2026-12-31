#ifndef SEARCH
#define SEARCH

#include <array>
#include <random>
#include <vector>
#include "position.h"

// How good a position is for each player, in the order of the rules. It is
// roughly the chance to win, so the numbers add up to 1.
using Values = std::array<float, MAX_PLAYERS>;

Values WinValues(int winner);

// A win far away is worth a bit less than a win now. Without this the computer
// has no reason to finish a game that it is winning.
const float DISCOUNT = 0.99f;
Values Discounted(Values values, int players, float factor = DISCOUNT);

// Monte Carlo tree search, the way AlphaZero does it. One simulation follows the
// most promising moves down to a new position, which the caller evaluates:
//
//   while (search.GetSimulations() < enough) {
//       if (const Position* leaf = search.FindLeaf())
//           search.Evaluate(<how likely each move is>, <values>);
//   }
class Search {
    private:
        struct Edge {
            int move;
            float prior;
            int child = -1;             // Node, or -1 if it has not been tried
            int visits = 0;
            float total = 0;            // Sum of the values for the player who moves
        };

        struct Node {
            Position position;
            int first_edge = 0;
            int edge_count = 0;         // 0 until it has been evaluated
            float value = 0;            // For the player who moves
        };

        std::vector<Node> nodes;
        std::vector<Edge> edges;
        std::vector<int> path;          // Edges from the root to the leaf
        std::vector<int> path_players;  // Who made each of those moves
        int leaf;
        int simulations;

        int BestEdge(const Node &node, int visits) const;
        void Backup(Values values);

    public:
        explicit Search(const Position &root);
        void Reset(const Position &root);
        const Position& GetRoot() const { return nodes[0].position; }
        int GetSimulations() const { return simulations; }

        // Returns null if the simulation ended in a finished game, which needs
        // no evaluation. The pointer is valid until Evaluate is called.
        const Position* FindLeaf();
        const Position& GetLeaf() const { return nodes[leaf].position; }
        // "priors" has one number per move. Illegal moves are ignored.
        void Evaluate(const float* priors, const Values &values);

        // Makes the search try unexpected moves too. For training only, and has
        // to be called after the root has been evaluated.
        void AddNoise(std::mt19937 &random);

        // Share of the simulations per move
        std::vector<float> GetPolicy() const;
        // Expected result for the player to move
        float GetValue() const;
        // Temperature 0 picks the best move, and higher ones are more random
        int PickMove(float temperature, std::mt19937 &random) const;
};

#endif
