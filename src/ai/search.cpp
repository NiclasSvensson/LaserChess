#include <algorithm>
#include <cmath>
#include "search.h"

const float EXPLORATION = 1.6f;
const float UNTRIED_PENALTY = 0.15f;    // Untried moves are assumed to be a bit worse
const float NOISE_SHARE = 0.25f;
const float NOISE_TOTAL = 10;           // Spread over all moves

Values WinValues(int winner) {
    Values values{};
    values[winner] = 1;
    return values;
}

Values Discounted(Values values, int players, float factor) {
    const float draw = 1.0f/players;
    for (int i = 0; i < players; i++)
        values[i] = draw + factor*(values[i] - draw);
    return values;
}

Search::Search(const Position &root) {
    Reset(root);
}

void Search::Reset(const Position &root) {
    nodes.clear();
    edges.clear();
    path.clear();
    path_players.clear();
    nodes.push_back({root});
    leaf = -1;
    simulations = 0;
}

int Search::BestEdge(const Node &node, int visits) const {
    const float spread = EXPLORATION*std::sqrt(static_cast<float>(std::max(1, visits)));
    const float untried = std::max(0.0f, node.value - UNTRIED_PENALTY);

    int best = node.first_edge;
    float best_score = -1;
    for (int i = node.first_edge; i < node.first_edge + node.edge_count; i++) {
        const Edge &edge = edges[i];
        const float value = edge.visits > 0 ? edge.total/edge.visits : untried;
        const float score = value + spread*edge.prior/(1 + edge.visits);
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }
    return best;
}

const Position* Search::FindLeaf() {
    path.clear();
    path_players.clear();
    leaf = 0;
    int visits = simulations;

    while (nodes[leaf].edge_count > 0) {
        const int best = BestEdge(nodes[leaf], visits);
        path.push_back(best);
        path_players.push_back(nodes[leaf].position.GetActivePlayer());
        visits = edges[best].visits;

        if (edges[best].child < 0) {
            Position next = nodes[leaf].position;
            next.Play(edges[best].move);
            edges[best].child = static_cast<int>(nodes.size());
            nodes.push_back({next});
        }
        leaf = edges[best].child;
    }

    const Position &position = nodes[leaf].position;
    if (position.IsOver()) {
        Backup(WinValues(position.GetActivePlayer()));
        return nullptr;
    }
    return &position;
}

void Search::Evaluate(const float* priors, const Values &values) {
    Node &node = nodes[leaf];
    node.first_edge = static_cast<int>(edges.size());
    node.value = values[node.position.GetActivePlayer()];

    float sum = 0;
    for (int move = 0; move < node.position.GetMoveCount(); move++) {
        if (node.position.IsLegal(move)) {
            edges.push_back({move, priors[move]});
            sum += priors[move];
        }
    }
    node.edge_count = static_cast<int>(edges.size()) - node.first_edge;
    for (int i = node.first_edge; i < static_cast<int>(edges.size()); i++)
        edges[i].prior = sum > 0 ? edges[i].prior/sum : 1.0f/node.edge_count;

    Backup(values);
}

void Search::Backup(Values values) {
    const int players = nodes[0].position.GetPlayerCount();
    for (int i = static_cast<int>(path.size()) - 1; i >= 0; i--) {
        values = Discounted(values, players);
        edges[path[i]].visits++;
        edges[path[i]].total += values[path_players[i]];
    }
    simulations++;
    leaf = -1;
}

void Search::AddNoise(std::mt19937 &random) {
    std::gamma_distribution<float> gamma(NOISE_TOTAL/nodes[0].edge_count);
    std::vector<float> noise;
    float sum = 1e-9f;
    for (int i = 0; i < nodes[0].edge_count; i++) {
        noise.push_back(gamma(random));
        sum += noise.back();
    }
    for (int i = 0; i < nodes[0].edge_count; i++) {
        float &prior = edges[nodes[0].first_edge + i].prior;
        prior += NOISE_SHARE*(noise[i]/sum - prior);
    }
}

std::vector<float> Search::GetPolicy() const {
    std::vector<float> policy(GetRoot().GetMoveCount(), 0);
    float sum = 0;
    for (int i = 0; i < nodes[0].edge_count; i++)
        sum += edges[nodes[0].first_edge + i].visits;
    for (int i = 0; i < nodes[0].edge_count; i++) {
        const Edge &edge = edges[nodes[0].first_edge + i];
        policy[edge.move] = sum > 0 ? edge.visits/sum : edge.prior;
    }
    return policy;
}

float Search::GetValue() const {
    float total = 0;
    int visits = 0;
    for (int i = 0; i < nodes[0].edge_count; i++) {
        total += edges[nodes[0].first_edge + i].total;
        visits += edges[nodes[0].first_edge + i].visits;
    }
    return visits > 0 ? total/visits : nodes[0].value;
}

int Search::PickMove(float temperature, std::mt19937 &random) const {
    std::vector<float> policy = GetPolicy();
    const auto best = std::max_element(policy.begin(), policy.end());
    if (temperature <= 0)
        return static_cast<int>(best - policy.begin());

    const float highest = *best;
    for (float &share : policy)
        share = share > 0 ? std::pow(share/highest, 1/temperature) : 0;
    return std::discrete_distribution<int>(policy.begin(), policy.end())(random);
}
