"""The neural network, and how it is saved for the game."""

import struct

import torch
import torch.nn.functional as F
from torch import nn

import game

FILE_VERSION = 1
PLANE_MIRROR = 4
PLANE_OWN_WORKING = 5


class Conv(nn.Module):
    """A 3x3 convolution. With two players, the left and right edges of the board
    are connected by portals, so there the grid continues on the other side."""

    def __init__(self, inputs, outputs, wraps):
        super().__init__()
        self.wraps = wraps
        self.conv = nn.Conv2d(inputs, outputs, 3)

    def forward(self, x):
        if self.wraps:
            x = F.pad(F.pad(x, (1, 1, 0, 0), mode="circular"), (0, 0, 1, 1))
        else:
            x = F.pad(x, (1, 1, 1, 1))
        return self.conv(x)


class Block(nn.Module):
    def __init__(self, channels, wraps):
        super().__init__()
        self.first = Conv(channels, channels, wraps)
        self.second = Conv(channels, channels, wraps)
        # Each block does nothing to begin with, which keeps the training stable
        # without normalization layers. Those would have trouble with two sizes.
        nn.init.zeros_(self.second.conv.weight)
        nn.init.zeros_(self.second.conv.bias)

    def forward(self, x):
        return F.relu(x + self.second(F.relu(self.first(x))))


class Network(nn.Module):
    """Takes planes of any board size. See src/ai/planes.h for what they contain."""

    def __init__(self, players, channels=64, blocks=6, head=32, hidden=64):
        super().__init__()
        self.settings = dict(players=players, channels=channels, blocks=blocks, head=head, hidden=hidden)
        wraps = players == 2
        self.input = Conv(game.plane_count(players), channels, wraps)
        self.blocks = nn.Sequential(*[Block(channels, wraps) for _ in range(blocks)])
        self.policy_hidden = nn.Conv2d(channels, head, 1)
        self.policy_out = nn.Conv2d(head, 1, 1)
        self.value_hidden = nn.Conv2d(channels, head, 1)
        self.value_middle = nn.Linear(2*head, hidden)
        self.value_out = nn.Linear(hidden, players)

    def forward(self, planes):
        """Returns the scores of the moves, one per grid cell, and of the players,
        starting with the active one. Softmax turns them into probabilities."""
        x = self.blocks(F.relu(self.input(planes)))

        policy = self.policy_out(F.relu(self.policy_hidden(x))).flatten(1).float()
        legal = (planes[:, PLANE_MIRROR] + planes[:, PLANE_OWN_WORKING]).flatten(1) > 0
        policy = policy.masked_fill(~legal, -1e9)

        value = F.relu(self.value_hidden(x))
        pooled = torch.cat([value.mean((2, 3)), value.amax((2, 3))], 1)
        return policy, self.value_out(F.relu(self.value_middle(pooled))).float()

    def export(self, path):
        """Writes the file that src/ai/network.cpp reads."""
        s = self.settings
        layers = [self.input.conv]
        for block in self.blocks:
            layers += [block.first.conv, block.second.conv]
        layers += [self.policy_hidden, self.policy_out, self.value_hidden, self.value_middle, self.value_out]

        with open(path, "wb") as file:
            file.write(b"LCAI")
            file.write(struct.pack("<7i", FILE_VERSION, s["players"], game.plane_count(s["players"]),
                                   s["channels"], s["blocks"], s["head"], s["hidden"]))
            for layer in layers:
                file.write(layer.weight.detach().cpu().float().numpy().astype("<f4").tobytes())
                file.write(layer.bias.detach().cpu().float().numpy().astype("<f4").tobytes())
