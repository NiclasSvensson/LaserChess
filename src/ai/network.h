#ifndef NETWORK
#define NETWORK

#include <istream>
#include <string>
#include <vector>
#include "position.h"
#include "search.h"

// Runs a network that was trained in Python. The calculations have to be the
// same as in training/network.py, and training/test_network.py checks that.
class Network {
    private:
        struct Conv {
            int in;
            int out;
            int kernel;                     // 1 or 3 tiles wide
            std::vector<float> weights;     // [neighbor][in][out]
            std::vector<float> bias;
        };

        struct Linear {
            int in;
            int out;
            std::vector<float> weights;     // [in][out]
            std::vector<float> bias;
        };

        int players;
        Conv input;
        std::vector<Conv> blocks;           // Two for each residual block
        Conv policy_hidden;
        Conv policy_out;
        Conv value_hidden;
        Linear value_middle;
        Linear value_out;

        static Conv ReadConv(std::istream &file, int in, int out, int kernel);
        static Linear ReadLinear(std::istream &file, int in, int out);

    public:
        // Throws std::runtime_error if the file is missing or broken
        explicit Network(const std::string &path);
        int GetPlayers() const { return players; }

        // How likely each move is to be the best, and how good the position is
        void Evaluate(const Position &position, std::vector<float> &priors, Values &values) const;
};

#endif
