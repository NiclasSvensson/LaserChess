// Makes the C++ code available in Python as the module "laserchess"
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "planes.h"
#include "gamepool.h"
#include "network.h"

namespace py = pybind11;
using Floats = py::array_t<float, py::array::c_style | py::array::forcecast>;

PYBIND11_MODULE(laserchess, module) {
    module.attr("BOT") = BOT;
    module.def("plane_count", &PlaneCount);

    py::class_<Position>(module, "Position")
        .def(py::init<int, int>(), py::arg("size"), py::arg("players"))
        .def_property_readonly("active", &Position::GetActivePlayer)
        .def_property_readonly("over", &Position::IsOver)
        .def("legal_moves", &Position::GetLegalMoves)
        .def("play", &Position::Play)
        .def("copy", [](const Position &position) { return position; })
        .def("turns", [](const Position &position) {
            std::vector<int> turns;
            for (int i = 0; i < position.GetSize()*position.GetSize(); i++)
                turns.push_back(position.GetTurns(i));
            return turns;
        })
        .def("working", [](const Position &position) {
            std::vector<bool> working;
            for (int i = 0; i < position.GetPlayerCount()*position.GetSize(); i++)
                working.push_back(position.IsWorking(i));
            return working;
        })
        // The tiles that a laser passes, and the turret it breaks (or -1)
        .def("shoot", [](const Position &position, int turret) {
            Position::Path path;
            position.Shoot(turret, &path);
            std::vector<std::pair<int, int>> cells;
            for (int i = 0; i < path.length; i++)
                cells.emplace_back(path.cells[i].col, path.cells[i].row);
            return std::make_pair(cells, path.target);
        })
        .def("grid_index", [](const Position &position, int move) { return GridIndex(position, move); })
        .def("features", [](const Position &position) {
            const int size = position.GetSize(), players = position.GetPlayerCount();
            py::array_t<std::uint8_t> result({PlaneCount(players), GridRows(size), GridCols(size, players)});
            WriteFeatures(position, result.mutable_data());
            return result;
        });

    py::class_<Network>(module, "Network")
        .def(py::init<const std::string&>())
        // Probability per move, and value per player in the order of the rules
        .def("evaluate", [](const Network &network, const Position &position) {
            std::vector<float> priors;
            Values values;
            network.Evaluate(position, priors, values);
            return std::make_pair(priors, std::vector<float>(values.begin(), values.begin() + network.GetPlayers()));
        });

    py::class_<FinishedGame>(module, "FinishedGame")
        .def_readonly("size", &FinishedGame::size)
        .def_readonly("winner", &FinishedGame::winner)
        .def_readonly("score", &FinishedGame::score)
        .def_readonly("start", &FinishedGame::start)
        .def_readonly("moves", &FinishedGame::moves)
        .def_readonly("values", &FinishedGame::values);

    py::class_<PoolSettings>(module, "PoolSettings")
        .def(py::init<>())
        .def_readwrite("size", &PoolSettings::size)
        .def_readwrite("players", &PoolSettings::players)
        .def_readwrite("games", &PoolSettings::games)
        .def_readwrite("simulations", &PoolSettings::simulations)
        .def_readwrite("quick_simulations", &PoolSettings::quick_simulations)
        .def_readwrite("full_share", &PoolSettings::full_share)
        .def_readwrite("bot_simulations", &PoolSettings::bot_simulations)
        .def_readwrite("bot_mistakes", &PoolSettings::bot_mistakes)
        .def_readwrite("varied_starts", &PoolSettings::varied_starts)
        .def_readwrite("training", &PoolSettings::training)
        .def_readwrite("random_moves", &PoolSettings::random_moves)
        .def_readwrite("warm_moves", &PoolSettings::warm_moves)
        .def_readwrite("max_moves", &PoolSettings::max_moves)
        .def_readwrite("evaluators", &PoolSettings::evaluators)
        .def_readwrite("seed", &PoolSettings::seed);

    py::class_<GamePool>(module, "GamePool")
        .def(py::init<const PoolSettings&>())
        // Positions that need the network, and which network each of them needs
        .def("collect", [](GamePool &pool) {
            int count;
            {
                py::gil_scoped_release release;
                count = pool.Collect();
            }
            const PoolSettings &settings = pool.GetSettings();
            py::array_t<std::uint8_t> features({count, pool.GetPlanes(), GridRows(settings.size),
                                                GridCols(settings.size, settings.players)});
            py::array_t<std::int32_t> evaluators(count);
            pool.WriteWaiting(features.mutable_data(), evaluators.mutable_data());
            return std::make_pair(features, evaluators);
        })
        .def("feed", [](GamePool &pool, const Floats &policy, const Floats &values) {
            if (policy.ndim() != 2 || policy.shape(1) != pool.GetCells() || values.ndim() != 2
                || values.shape(1) != pool.GetSettings().players || policy.shape(0) != values.shape(0)
                || policy.shape(0) != pool.CountWaiting())
                throw py::value_error("Wrong shape");
            const float* policy_data = policy.data();
            const float* value_data = values.data();
            py::gil_scoped_release release;
            pool.Feed(policy_data, value_data);
        })
        .def("count_samples", &GamePool::CountSamples)
        // Features, move probabilities and results
        .def("take_samples", [](GamePool &pool) {
            const PoolSettings &settings = pool.GetSettings();
            const int count = pool.CountSamples();
            py::array_t<std::uint8_t> features({count, pool.GetPlanes(), GridRows(settings.size),
                                                GridCols(settings.size, settings.players)});
            py::array_t<float> policy({count, pool.GetCells()});
            py::array_t<float> values({count, settings.players});
            pool.TakeSamples(features.mutable_data(), policy.mutable_data(), values.mutable_data());
            return py::make_tuple(features, policy, values);
        })
        .def("take_results", &GamePool::TakeResults);
}
