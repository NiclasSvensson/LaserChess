// Plays random games with Rules and Position side by side, and checks that they
// always agree
#include <cstdlib>
#include <iostream>
#include <random>
#include "position.h"

static void Check(bool ok, const char* what) {
    if (!ok) {
        std::cerr << "FAILED: " << what << "\n";
        std::exit(1);
    }
}

int main() {
    std::mt19937 random(1);
    int moves = 0, shots = 0, loops = 0, wins = 0;

    for (int game = 0; game < 4000; game++) {
        const int size = BOARD_SIZES[game % 2];
        const int players = PLAYER_COUNTS[game/2 % 2];
        Rules rules(size, 1, players);
        Position position(size, players);

        while (!rules.IsOver()) {
            for (int i = 0; i < size*size; i++)
                Check(position.GetTurns(i) == rules.GetTurns({i % size, i/size}), "mirrors");
            for (int i = 0; i < rules.GetTurretCount(); i++) {
                Check(position.IsWorking(i) == !rules.IsBroken(i), "broken turrets");
                Check(position.GetTurretCell(i) == rules.GetTurretCell(i), "turret places");

                Position::Path path;
                const int target = position.Shoot(i, &path);
                const Shot shot = rules.Shoot(i);
                Check(target == shot.target.value_or(-1), "targets");
                Check(target == path.target, "path targets");
                int tiles = 0;
                for (const ShotStep &step : shot.steps) {
                    if (step.kind == ShotStep::Kind::Through || step.kind == ShotStep::Kind::Turn)
                        Check(tiles < path.length && path.cells[tiles++] == step.cell, "paths");
                }
                Check(tiles == path.length, "path lengths");
                loops += target < 0;
            }
            Check(position.GetActivePlayer() == rules.GetActivePlayer(), "turns");
            Check(!position.IsOver(), "game not over");

            const std::vector<int> legal = position.GetLegalMoves();
            const int move = legal[random() % legal.size()];
            position.Play(move);
            if (move < size*size) {
                rules.Rotate({move % size, move/size});
            } else {
                const Shot shot = rules.Shoot(rules.GetActivePlayer()*size + move - size*size);
                if (shot.target)
                    rules.Break(*shot.target);
                shots++;
            }
            rules.EndTurn();
            moves++;
        }
        Check(position.IsOver() && position.GetActivePlayer() == rules.GetActivePlayer(), "winner");
        wins++;
    }

    Check(loops > 0, "no laser got stuck, so that was not tested");
    std::cout << "The rules agree: " << wins << " games, " << moves << " moves, " << shots << " shots, "
              << loops << " stuck lasers\n";
}
