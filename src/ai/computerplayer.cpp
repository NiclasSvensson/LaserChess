#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include "computerplayer.h"
#include "search.h"

const float SHORTEST_SECONDS = 0.7f;    // So that you have time to see what happens
const float LONGEST_SECONDS = 3;
const float CLOCK_SHARE = 0.04f;        // Never uses more than this much of its time

struct Strength {
    int simulations;
    float mistakes;         // How many of the moves just turn a random mirror
};

static Strength GetStrength(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return {12, 0.5f};
        case Difficulty::Medium: return {80, 0.15f};
        default: return {1000, 0};
    }
}

std::string DifficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "EASY";
        case Difficulty::Medium: return "MEDIUM";
        case Difficulty::Hard: return "HARD";
        default: return "OFF";
    }
}

std::shared_ptr<const Network> LoadNetwork(const std::string &asset_dir, int players) {
    try {
        auto network = std::make_shared<Network>(asset_dir + "/ai/" + std::to_string(players) + "players.bin");
        if (network->GetPlayers() != players)
            throw std::runtime_error("The network is for another number of players");
        return network;
    } catch (const std::runtime_error &error) {
        std::cerr << "No computer player for " << players << " players: " << error.what() << "\n";
        return nullptr;
    }
}

ComputerPlayer::ComputerPlayer(std::shared_ptr<const Network> network, Difficulty difficulty)
    : network(std::move(network)), difficulty(difficulty), random(std::random_device{}()),
      stop(false), done(false), move(-1), waited(0) {}

ComputerPlayer::~ComputerPlayer() {
    Cancel();
}

void ComputerPlayer::Cancel() {
    stop = true;
    if (thread.joinable())
        thread.join();
    stop = false;
    done = false;
    waited = 0;
}

std::optional<ComputerPlayer::Move> ComputerPlayer::Update(const Rules &rules, float seconds) {
    if (!thread.joinable()) {
        const float left = rules.GetPlayers()[rules.GetActivePlayer()].seconds_left;
        const float time_limit = std::min(LONGEST_SECONDS, CLOCK_SHARE*left);
        thread = std::thread(&ComputerPlayer::Think, this, Position(rules), time_limit);
    }

    waited += seconds;
    const float left = rules.GetPlayers()[rules.GetActivePlayer()].seconds_left;
    if (!done || waited < std::min(SHORTEST_SECONDS, CLOCK_SHARE*left))
        return std::nullopt;

    const int chosen = move;
    Cancel();

    const int size = rules.GetSize();
    Move result;
    if (chosen < size*size)
        result.mirror = Cell{chosen % size, chosen/size};
    else
        result.turret = rules.GetActivePlayer()*size + chosen - size*size;
    return result;
}

void ComputerPlayer::Think(Position position, float time_limit) {
    const auto start = std::chrono::steady_clock::now();
    const Strength strength = GetStrength(difficulty);

    Search search(position);
    std::vector<float> priors;
    Values values;
    while (!stop && search.GetSimulations() < strength.simulations) {
        const std::chrono::duration<float> used = std::chrono::steady_clock::now() - start;
        if (used.count() > time_limit && search.GetSimulations() > 1)
            break;

        if (const Position* leaf = search.FindLeaf()) {
            network->Evaluate(*leaf, priors, values);
            search.Evaluate(priors.data(), values);
        }
    }

    if (std::uniform_real_distribution<float>()(random) < strength.mistakes)
        move = random() % (position.GetSize()*position.GetSize());
    else
        move = stop ? -1 : search.PickMove(0, random);
    done = true;
}
