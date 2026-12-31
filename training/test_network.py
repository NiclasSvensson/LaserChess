"""Checks that the network gives the same answers in C++ as in Python."""

import random
import tempfile
from pathlib import Path

import torch

import game
from network import Network


def main():
    torch.manual_seed(1)
    random.seed(1)
    worst = 0
    with tempfile.TemporaryDirectory() as folder:
        for players in (2, 4):
            network = Network(players)
            with torch.no_grad():       # Make sure that every layer matters
                for block in network.blocks:
                    torch.nn.init.normal_(block.second.conv.weight, std=0.02)
            path = Path(folder)/"network.bin"
            network.export(path)
            exported = game.Network(str(path))

            for number in range(200):
                position = game.Position(random.choice((4, 6)), players)
                for _ in range(random.randrange(30)):
                    if not position.over:
                        position.play(random.choice(position.legal_moves()))
                if position.over:
                    continue

                planes = torch.from_numpy(position.features()).float()[None]
                with torch.no_grad():
                    policy, value = network(planes)
                policy, value = policy.softmax(1)[0], value.softmax(1)[0]

                priors, values = exported.evaluate(position)
                for move, prior in enumerate(priors):
                    expected = policy[position.grid_index(move)].item() if move in position.legal_moves() else 0
                    worst = max(worst, abs(prior - expected))
                for player, result in enumerate(values):
                    worst = max(worst, abs(result - value[(player - position.active) % players].item()))
                assert abs(sum(priors) - 1) < 1e-4 and policy[policy > 0].numel() == len(position.legal_moves())
    assert worst < 1e-4, f"The answers differ by {worst}"
    print(f"The network is the same in C++ and Python (largest difference {worst:.1e})")


if __name__ == "__main__":
    main()
