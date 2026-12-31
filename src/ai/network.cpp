#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include "planes.h"
#include "network.h"

// Compiles the function twice, and the faster one is used if the processor has
// the instructions for it
#if defined(__GNUC__) && !defined(__clang__) && defined(__x86_64__) && defined(__linux__)
#define FAST __attribute__((target_clones("arch=haswell", "default")))
#else
#define FAST
#endif

const std::int32_t FILE_VERSION = 1;

static std::vector<float> ReadFloats(std::istream &file, std::size_t count) {
    std::vector<float> values(count);
    file.read(reinterpret_cast<char*>(values.data()), count*sizeof(float));
    if (!file)
        throw std::runtime_error("The network file is too short");
    return values;
}

Network::Conv Network::ReadConv(std::istream &file, int in, int out, int kernel) {
    // PyTorch has the order [out][in][neighbor]
    const int area = kernel*kernel;
    const std::vector<float> raw = ReadFloats(file, static_cast<std::size_t>(out)*in*area);
    Conv conv{in, out, kernel, std::vector<float>(raw.size()), ReadFloats(file, out)};
    for (int o = 0; o < out; o++) {
        for (int i = 0; i < in; i++) {
            for (int k = 0; k < area; k++)
                conv.weights[(k*in + i)*out + o] = raw[(o*in + i)*area + k];
        }
    }
    return conv;
}

Network::Linear Network::ReadLinear(std::istream &file, int in, int out) {
    const std::vector<float> raw = ReadFloats(file, static_cast<std::size_t>(out)*in);
    Linear linear{in, out, std::vector<float>(raw.size()), ReadFloats(file, out)};
    for (int o = 0; o < out; o++) {
        for (int i = 0; i < in; i++)
            linear.weights[i*out + o] = raw[o*in + i];
    }
    return linear;
}

Network::Network(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Could not open " + path);

    char magic[4];
    std::int32_t header[7];     // version, players, planes, channels, blocks, head channels, hidden
    file.read(magic, sizeof magic);
    file.read(reinterpret_cast<char*>(header), sizeof header);
    if (!file || std::memcmp(magic, "LCAI", 4) != 0 || header[0] != FILE_VERSION)
        throw std::runtime_error(path + " is not a network for this version of the game");

    players = header[1];
    const int channels = header[3], block_count = header[4], head = header[5], hidden = header[6];
    if ((players != 2 && players != 4) || header[2] != PlaneCount(players)
        || channels < 1 || channels > 1024 || block_count < 0 || block_count > 100
        || head < 1 || head > 1024 || hidden < 1 || hidden > 4096)
        throw std::runtime_error(path + " has an unknown shape");

    input = ReadConv(file, header[2], channels, 3);
    for (int i = 0; i < 2*block_count; i++)
        blocks.push_back(ReadConv(file, channels, channels, 3));
    policy_hidden = ReadConv(file, channels, head, 1);
    policy_out = ReadConv(file, head, 1, 1);
    value_hidden = ReadConv(file, channels, head, 1);
    value_middle = ReadLinear(file, 2*head, hidden);
    value_out = ReadLinear(file, hidden, players);
}

// out += factor*weights for every non-zero input. About half of them are zero.
FAST static void MultiplyAdd(const float* x, const float* weights, int in, int out, float* sum) {
    for (int i = 0; i < in; i++) {
        const float factor = x[i];
        if (factor == 0)
            continue;
        const float* row = weights + i*out;
        for (int o = 0; o < out; o++)
            sum[o] += factor*row[o];
    }
}

static void Relu(std::vector<float> &values) {
    for (float &value : values)
        value = std::max(0.0f, value);
}

static void Softmax(float* values, int count) {
    const float highest = *std::max_element(values, values + count);
    float sum = 0;
    for (int i = 0; i < count; i++)
        sum += values[i] = std::exp(values[i] - highest);
    for (int i = 0; i < count; i++)
        values[i] /= sum;
}

void Network::Evaluate(const Position &position, std::vector<float> &priors, Values &values) const {
    const int size = position.GetSize();
    const int rows = GridRows(size);
    const int cols = GridCols(size, players);
    const int cells = rows*cols;

    // All the numbers of one tile are stored next to each other
    auto run = [&](const Conv &conv, const std::vector<float> &x) {
        std::vector<float> result(cells*conv.out);
        const int reach = conv.kernel/2;
        for (int row = 0; row < rows; row++) {
            for (int col = 0; col < cols; col++) {
                float* sum = &result[(row*cols + col)*conv.out];
                std::copy(conv.bias.begin(), conv.bias.end(), sum);
                for (int dy = -reach; dy <= reach; dy++) {
                    for (int dx = -reach; dx <= reach; dx++) {
                        const int y = row + dy;
                        int px = col + dx;
                        if (players == 2)
                            px = (px + cols) % cols;    // Through the portal
                        if (y < 0 || y >= rows || px < 0 || px >= cols)
                            continue;
                        const int neighbor = (dy + reach)*conv.kernel + dx + reach;
                        MultiplyAdd(&x[(y*cols + px)*conv.in], &conv.weights[neighbor*conv.in*conv.out],
                                    conv.in, conv.out, sum);
                    }
                }
            }
        }
        return result;
    };
    auto run_linear = [](const Linear &linear, const std::vector<float> &x) {
        std::vector<float> result = linear.bias;
        MultiplyAdd(x.data(), linear.weights.data(), linear.in, linear.out, result.data());
        return result;
    };

    std::uint8_t planes[MAX_PLANES*MAX_CELLS];
    WriteFeatures(position, planes);
    std::vector<float> x(cells*input.in);
    for (int plane = 0; plane < input.in; plane++) {
        for (int i = 0; i < cells; i++)
            x[i*input.in + plane] = planes[plane*cells + i];
    }

    x = run(input, x);
    Relu(x);
    for (std::size_t i = 0; i < blocks.size(); i += 2) {
        std::vector<float> change = run(blocks[i], x);
        Relu(change);
        change = run(blocks[i + 1], change);
        for (std::size_t j = 0; j < x.size(); j++)
            x[j] = std::max(0.0f, x[j] + change[j]);
    }

    std::vector<float> policy = run(policy_hidden, x);
    Relu(policy);
    policy = run(policy_out, policy);

    // Illegal moves get probability 0
    const std::vector<int> moves = position.GetLegalMoves();
    std::vector<float> scores;
    for (const int move : moves)
        scores.push_back(policy[GridIndex(position, move)]);
    Softmax(scores.data(), static_cast<int>(scores.size()));
    priors.assign(position.GetMoveCount(), 0);
    for (std::size_t i = 0; i < moves.size(); i++)
        priors[moves[i]] = scores[i];

    // The average and the highest number over the grid work for any board size
    std::vector<float> value = run(value_hidden, x);
    Relu(value);
    const int head = value_hidden.out;
    std::vector<float> pooled(2*head, 0);
    for (int i = 0; i < cells; i++) {
        for (int j = 0; j < head; j++) {
            pooled[j] += value[i*head + j]/cells;
            pooled[head + j] = std::max(pooled[head + j], value[i*head + j]);
        }
    }
    std::vector<float> middle = run_linear(value_middle, pooled);
    Relu(middle);
    std::vector<float> result = run_linear(value_out, middle);
    Softmax(result.data(), players);

    // The network counts the players from the active one
    values = {};
    for (int i = 0; i < players; i++)
        values[(position.GetActivePlayer() + i) % players] = result[i];
}
