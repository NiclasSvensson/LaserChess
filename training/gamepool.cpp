#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>
#include "gamepool.h"

// Each player's share of the working turrets
static Values TurretShares(const Position &position) {
    const int size = position.GetSize();
    Values values{};
    float sum = 0;
    for (int turret = 0; turret < position.GetPlayerCount()*size; turret++) {
        if (position.IsWorking(turret)) {
            values[turret/size]++;
            sum++;
        }
    }
    for (float &value : values)
        value /= sum;
    return values;
}

GamePool::GamePool(const PoolSettings &settings) : settings(settings) {
    for (int i = 0; i < settings.games; i++) {
        const Position position(settings.size, settings.players);
        // Two games in a row have the same opening but switched places
        const std::uint32_t seed = settings.seed + (settings.training ? i : i/2);
        games.push_back({position, position, Search(position), std::mt19937(seed), {}, {}, {}, {}, {}});
        Start(games.back(), i);
    }
}

void GamePool::Start(Game &game, int number) {
    game.position = Position(settings.size, settings.players);
    game.moves.clear();
    game.values.clear();
    game.samples.clear();

    game.evaluators = settings.evaluators;
    if (game.evaluators.empty())
        game.evaluators.assign(settings.players, 0);
    std::rotate(game.evaluators.begin(), game.evaluators.begin() + number % 2, game.evaluators.end());

    std::uniform_real_distribution<float> share;
    const int size = settings.size;
    const bool varied = share(game.random) < settings.varied_starts;
    const int turns = game.random() % (varied ? 3*size*size : settings.random_moves + 1);
    for (int i = 0; i < turns; i++)
        game.position.Play(game.random() % (size*size));

    if (varied) {
        // About as many for everybody, and at least one turret is left
        const int broken = game.random() % size;
        for (int player = 0; player < settings.players; player++) {
            const int count = std::clamp(broken + static_cast<int>(game.random() % 3) - 1, 0, size - 1);
            for (int i = 0; i < count; i++)
                game.position.Break(player*size + game.random() % size);
        }
    }
    game.start = game.position;
    PrepareMove(game);
}

void GamePool::PrepareMove(Game &game) {
    game.search.Reset(game.position);
    game.full = std::uniform_real_distribution<float>()(game.random) < settings.full_share;
    if (game.evaluators[game.position.GetActivePlayer()] == BOT)
        game.target = settings.bot_simulations;
    else
        game.target = game.full ? settings.simulations : settings.quick_simulations;
}

void GamePool::Answer(Game &game, const float* priors, const Values &values) {
    const bool root = game.search.GetSimulations() == 0;
    game.search.Evaluate(priors, values);
    if (root && settings.training && game.full)
        game.search.AddNoise(game.random);
}

void GamePool::Advance(Game &game) {
    while (!game.finished) {
        if (game.search.GetSimulations() >= game.target) {
            MakeMove(game);
            continue;
        }

        const Position* leaf = game.search.FindLeaf();
        if (!leaf)
            continue;
        if (game.evaluators[game.position.GetActivePlayer()] != BOT) {
            game.waiting = true;
            return;
        }

        // The bot likes all moves equally and counts turrets
        const std::vector<float> priors(leaf->GetMoveCount(), 1);
        Answer(game, priors.data(), TurretShares(*leaf));
    }
}

void GamePool::MakeMove(Game &game) {
    const int number = static_cast<int>(game.moves.size());
    const int player = game.position.GetActivePlayer();

    if (settings.training && game.full) {
        Sample sample;
        sample.features.resize(GetPlanes()*GetCells());
        WriteFeatures(game.position, sample.features.data());
        sample.policy.assign(GetCells(), 0);
        const std::vector<float> policy = game.search.GetPolicy();
        for (int move = 0; move < static_cast<int>(policy.size()); move++)
            sample.policy[GridIndex(game.position, move)] += policy[move];
        sample.player = player;
        sample.move_number = number;
        game.samples.push_back(std::move(sample));
    }

    const float temperature = number < settings.warm_moves ? 1.0f : settings.training ? 0.25f : 0.0f;
    int move = game.search.PickMove(temperature, game.random);
    if (game.evaluators[player] == BOT
        && std::uniform_real_distribution<float>()(game.random) < settings.bot_mistakes) {
        const std::vector<int> legal = game.position.GetLegalMoves();
        move = legal[game.random() % legal.size()];
    }
    game.moves.push_back(move);
    game.values.push_back(game.search.GetValue());
    game.position.Play(move);

    const int played = number + 1;
    if (!game.position.IsOver() && played < settings.max_moves) {
        PrepareMove(game);
        return;
    }

    const int winner = game.position.IsOver() ? game.position.GetActivePlayer() : -1;
    // An unfinished game counts as better for those with more turrets left. In the
    // beginning hardly any game is finished, and this gives something to learn from.
    game.result = winner < 0 ? TurretShares(game.position) : WinValues(winner);
    for (Sample &sample : game.samples)
        sample.result = Discounted(game.result, settings.players, std::pow(DISCOUNT, played - sample.move_number));
    game.finished = true;       // Collect takes care of the rest
}

int GamePool::Collect() {
    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < static_cast<int>(games.size()); i++) {
        if (!games[i].waiting)
            Advance(games[i]);
    }

    // Finished games, one at a time since they all write to the same lists
    waiting.clear();
    for (int i = 0; i < static_cast<int>(games.size()); i++) {
        Game &game = games[i];
        while (game.finished && !game.moves.empty()) {
            const int winner = game.position.IsOver() ? game.position.GetActivePlayer() : -1;
            float score = 0;
            for (int player = 0; player < settings.players; player++)
                score += game.evaluators[player] == 0 ? game.result[player] : 0;
            results.push_back({settings.size, winner, score, game.start, game.moves, game.values});
            std::move(game.samples.begin(), game.samples.end(), std::back_inserter(samples));
            game.moves.clear();
            if (settings.training) {
                game.finished = false;
                Start(game, i);
                Advance(game);
            }
        }
        if (game.waiting)
            waiting.push_back(i);
    }
    return static_cast<int>(waiting.size());
}

void GamePool::WriteWaiting(std::uint8_t* features, std::int32_t* evaluators) const {
    const int length = GetPlanes()*GetCells();
    #pragma omp parallel for
    for (int i = 0; i < static_cast<int>(waiting.size()); i++) {
        const Game &game = games[waiting[i]];
        WriteFeatures(game.search.GetLeaf(), features + static_cast<std::size_t>(i)*length);
        evaluators[i] = game.evaluators[game.position.GetActivePlayer()];
    }
}

void GamePool::Feed(const float* policy, const float* values) {
    #pragma omp parallel for
    for (int i = 0; i < static_cast<int>(waiting.size()); i++) {
        Game &game = games[waiting[i]];
        const Position &leaf = game.search.GetLeaf();

        std::vector<float> priors(leaf.GetMoveCount());
        for (int move = 0; move < leaf.GetMoveCount(); move++)
            priors[move] = policy[static_cast<std::size_t>(i)*GetCells() + GridIndex(leaf, move)];

        Values result{};
        for (int j = 0; j < settings.players; j++)
            result[(leaf.GetActivePlayer() + j) % settings.players] = values[i*settings.players + j];
        game.waiting = false;
        Answer(game, priors.data(), result);
    }
    waiting.clear();
}

void GamePool::TakeSamples(std::uint8_t* features, float* policy, float* values) {
    for (const Sample &sample : samples) {
        features = std::copy(sample.features.begin(), sample.features.end(), features);
        policy = std::copy(sample.policy.begin(), sample.policy.end(), policy);
        for (int i = 0; i < settings.players; i++)
            *values++ = sample.result[(sample.player + i) % settings.players];
    }
    samples.clear();
}

std::vector<FinishedGame> GamePool::TakeResults() {
    return std::exchange(results, {});
}
