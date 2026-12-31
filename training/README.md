# Training the computer player

The computer player is a neural network that guides a tree search, trained by playing against itself (the AlphaZero method). PyTorch does the learning. The rules, the search and the self-play are written in C++, and the game uses the same rules and search.

# Setup

You need an NVIDIA graphics card for reasonable speed, about 6 GB of disk space, and:

```console
sudo apt install g++ cmake python3-dev python3-pip python3-venv
```

Then run this in the project folder. It creates `training/venv`, builds the C++ code and runs the tests. Run it again if you change C++ code in `src/core`, `src/ai` or `training`.

```console
training/setup.sh
```

# Train

```console
cd training
venv/bin/python train.py                # 2 players
venv/bin/python train.py --players 4    # 4 players
```

Follow it at <http://localhost:8000>. Stop with Ctrl+C whenever you like. The next start continues after the last finished round. To start from scratch, delete the folder in `training/runs`.

Whenever a test match shows that the network has become better, it is saved in `assets/ai`, and the game uses it the next time it starts.

- `--minutes 60` stops by itself after an hour.
- `--name experiment` trains in a folder of its own and leaves the game alone.
- `--help` shows all the settings.

Training needs up to 2.5 GB of free memory. If the computer runs out, Linux stops the training first, and you can continue from the last finished round. `--games` and `--buffer` make it use less.

To look at the progress without training, run `venv/bin/python dashboard.py`.

# What the dashboard shows

| Chart | Meaning |
|---|---|
| Strength (Elo) | From test matches against the best version so far. 100 more means winning about 64% of the points. |
| Score against the bot | The bot searches a bit and counts turrets, but every fifth move is random. This shows how well mistakes are punished. |
| Policy error | How far the network's first idea is from the move the search chose. |
| Value error | How wrong the network is about the result. |
| Length, draws | Of the self-play games. A game that reaches the move limit is a draw. |

The errors do not have to fall all the time, since the games get harder to predict as the play improves. Look at the first two charts to see if it gets better.

# How it works

One round is:

1. **Self-play.** 512 games per board size at the same time (256 with four players). For each move, the search tries up to 100 continuations, and the network tells it which moves look good and who is winning.
2. **Learning.** The network learns to predict the move that the search chose and the result of the game.
3. **Every fifth round, test matches** against the best version so far and against the bot.

One network plays both board sizes. Two and four players have separate ones. The difficulty decides how much the game searches, and how often it makes a mistake on purpose. See `src/ai/computerplayer.cpp`.

Careful players hardly ever lose a turret from the normal start, because nearly every threat can be stopped. That is why more than half of the training games start with turned mirrors and some broken turrets.

| File | Contents |
|---|---|
| `train.py` | The training |
| `network.py` | The neural network |
| `gamepool.cpp` | Plays many games at the same time |
| `bindings.cpp` | Makes the C++ code available in Python |
| `dashboard.py`, `dashboard.html` | The web page |
| `test_rules.cpp` | Checks that the fast rules in `src/ai/position.cpp` agree with `src/core/rules.cpp` |
| `test_network.py` | Checks that the network is the same in C++ and Python |
| `../src/ai/planes.h` | How a position is shown to the network |
