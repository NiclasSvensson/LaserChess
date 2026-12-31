"""Trains the computer player by letting it play against itself.

    venv/bin/python train.py                 2 players
    venv/bin/python train.py --players 4     4 players

Stop with Ctrl+C whenever you like. The next start continues from the last
finished round. The best network so far is saved in assets/ai, where the game
finds it. Follow the training at http://localhost:8000.
"""

import argparse
import copy
import json
import math
import time
from pathlib import Path

import game     # Before torch, since it changes a setting that torch reads
import numpy as np
import torch
import torch.nn.functional as F

import dashboard
from network import Network

ROOT = Path(__file__).parent
SIZES = (4, 6)

DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
torch.backends.cudnn.benchmark = True


class Buffer:
    """The latest positions from self-play, for one board size."""

    def __init__(self, capacity):
        self.capacity = capacity
        self.arrays = None
        self.count = 0
        self.next = 0

    def add(self, samples):
        if self.arrays is None:
            self.arrays = [np.zeros((self.capacity, *a.shape[1:]), a.dtype) for a in samples]
        amount = len(samples[0])
        places = (self.next + np.arange(amount)) % self.capacity
        for array, new in zip(self.arrays, samples):
            array[places] = new
        self.next = (self.next + amount) % self.capacity
        self.count = min(self.count + amount, self.capacity)

    def pick(self, amount, random):
        places = random.integers(self.count, size=amount)
        return [torch.from_numpy(a[places]).to(DEVICE, non_blocking=True) for a in self.arrays]


class Run:
    """The files of one training run, which the dashboard shows."""

    def __init__(self, folder):
        self.folder = folder
        folder.mkdir(parents=True, exist_ok=True)
        self.last_status = 0

    def write(self, name, data):
        # Replaced in one step, so that the dashboard never reads half a file
        temporary = self.folder/(name + ".new")
        temporary.write_text(json.dumps(data))
        temporary.replace(self.folder/name)

    def status(self, phase, progress, force=False, **extra):
        if force or time.time() - self.last_status > 1:
            self.last_status = time.time()
            self.write("status.json", dict(phase=phase, progress=progress, time=time.time(), **extra))

    def add_metrics(self, metrics):
        with open(self.folder/"metrics.jsonl", "a") as file:
            file.write(json.dumps(metrics) + "\n")

    def trim_metrics(self, last_round):
        """Removes rounds after the saved one, in case the training was interrupted
        between writing the two files."""
        path = self.folder/"metrics.jsonl"
        if path.exists():
            lines = [line for line in path.read_text().splitlines() if json.loads(line)["round"] <= last_round]
            path.write_text("".join(line + "\n" for line in lines))


def answer(pool, networks):
    """Lets the games in the pool take one step. Returns how many positions the
    networks looked at, which is 0 when all the games are finished."""
    features, evaluators = pool.collect()
    if len(features) == 0:
        return 0

    planes = torch.from_numpy(features).to(DEVICE).float()
    who = torch.from_numpy(evaluators).to(DEVICE)
    policy = torch.empty(len(features), features.shape[2]*features.shape[3], device=DEVICE)
    values = torch.empty(len(features), pool_players(features), device=DEVICE)
    with torch.inference_mode(), torch.autocast(DEVICE, torch.bfloat16):
        for number, network in enumerate(networks):
            chosen = (who == number).nonzero()[:, 0]
            if len(chosen):
                scores, results = network(planes[chosen])
                policy[chosen] = scores.softmax(1)
                values[chosen] = results.softmax(1)
    pool.feed(policy.cpu().numpy(), values.cpu().numpy())
    return len(features)


def pool_players(features):
    return (features.shape[1] - 8)//4


def pool_settings(options, size, **changes):
    settings = game.PoolSettings()
    settings.size = size
    settings.players = options.players
    settings.games = options.games
    settings.simulations = options.simulations
    settings.quick_simulations = max(8, options.simulations//5)
    settings.full_share = 0.3
    settings.max_moves = (100 if size == 4 else 160)*options.players//2
    for name, value in changes.items():
        setattr(settings, name, value)
    return settings


def play_match(options, networks, evaluators, size, seed, progress):
    """Returns the average score of network 0, from 0 to 1. The games come in pairs
    where the players switch places but the start is the same, so it is fair."""
    settings = pool_settings(options, size, games=options.match_games, training=False, full_share=1,
                             simulations=options.simulations//2,
                             evaluators=evaluators, warm_moves=4, random_moves=6, seed=seed)
    pool = game.GamePool(settings)
    results = []
    while answer(pool, networks):
        results += pool.take_results()
        progress(len(results)/settings.games)
    results += pool.take_results()
    return sum(result.score for result in results)/len(results)


def self_play(options, pools, buffers, network, run, status):
    """Plays until there are enough new positions of each board size."""
    network.eval()
    results = {}
    added = evaluated = 0
    start = time.time()
    for size, pool in pools.items():
        while pool.count_samples() < options.samples:
            evaluated += answer(pool, [network])
            done = list(pools).index(size) + pool.count_samples()/options.samples
            run.status("Playing against itself", done/len(pools), speed=evaluated/(time.time() - start), **status)
        results[size] = pool.take_results()
        samples = pool.take_samples()
        added += len(samples[0])
        buffers[size].add(samples)
    return results, added, evaluated/(time.time() - start)


def train(options, network, optimizer, buffers, steps, random, run, status):
    network.train()
    totals = np.zeros(2)
    for step in range(steps):
        planes, policy, values = buffers[SIZES[step % len(SIZES)]].pick(options.batch, random)
        with torch.autocast(DEVICE, torch.bfloat16):
            policy_scores, value_scores = network(planes.float())

        # How far the answers are from the targets. 0 is perfect.
        policy_loss = F.kl_div(policy_scores.log_softmax(1), policy, reduction="batchmean")
        value_loss = F.kl_div(value_scores.log_softmax(1), values, reduction="batchmean")

        optimizer.zero_grad(set_to_none=True)
        (policy_loss + value_loss).backward()
        torch.nn.utils.clip_grad_norm_(network.parameters(), 1.0)
        optimizer.step()

        totals += (policy_loss.item(), value_loss.item())
        run.status("Learning", (step + 1)/steps, **status)
    return totals/max(1, steps)


def describe_game(result, players):
    """Everything the dashboard needs to show a game, move by move."""
    position = result.start.copy()
    steps = []
    for move, value in zip(result.moves, result.values):
        step = dict(turns=position.turns(), working=position.working(), player=position.active, move=move, value=value)
        turret = move - result.size**2
        if turret >= 0:
            step["path"], step["target"] = position.shoot(position.active*result.size + turret)
        steps.append(step)
        position.play(move)
    steps.append(dict(turns=position.turns(), working=position.working(), player=position.active, move=None, value=None))
    return dict(size=result.size, players=players, winner=result.winner, steps=steps)


def elo_difference(score):
    score = min(max(score, 0.01), 0.99)
    return 400*math.log10(score/(1 - score))


def protect_other_programs():
    """If the computer runs out of memory, Linux should stop the training and not
    something else, like the editor. The training can always continue later."""
    try:
        Path("/proc/self/oom_score_adj").write_text("1000")
    except OSError:
        pass        # Not Linux


def read_options():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--players", type=int, choices=(2, 4), default=2)
    parser.add_argument("--rounds", type=int, help="stop after this many rounds in total")
    parser.add_argument("--minutes", type=float, help="stop after this long")
    parser.add_argument("--games", type=int, help="self-play games at the same time (default: 512, or 256 with 4 players)")
    parser.add_argument("--simulations", type=int, default=100, help="search per move in self-play")
    parser.add_argument("--samples", type=int, default=8000, help="new positions per board size and round")
    parser.add_argument("--reuse", type=float, default=4, help="how many times each position is trained on")
    parser.add_argument("--batch", type=int, default=512)
    parser.add_argument("--buffer", type=int, help="positions to remember per board size (default: 120000, or 60000 with 4 players)")
    parser.add_argument("--channels", type=int, default=64)
    parser.add_argument("--blocks", type=int, default=6)
    parser.add_argument("--match-every", type=int, default=5, help="rounds between the test matches")
    parser.add_argument("--match-games", type=int, default=100, help="games per board size in a test match")
    parser.add_argument("--name", help="folder in training/runs (default: 2players or 4players)")
    parser.add_argument("--export", type=Path, help="where to save the best network for the game")
    parser.add_argument("--port", type=int, default=8000, help="for the dashboard")
    options = parser.parse_args()
    # Four players have larger positions and longer games, which take more memory
    options.games = options.games or 1024//options.players
    options.buffer = options.buffer or 240000//options.players
    return options


def main():
    options = read_options()
    protect_other_programs()
    started = time.time()
    name = options.name or f"{options.players}players"
    # Only the standard run ends up in the game, so that experiments never do
    export = options.export or (None if options.name else ROOT.parent/"assets"/"ai"/f"{options.players}players.bin")
    run = Run(ROOT/"runs"/name)
    save_file = run.folder/"latest.pt"

    network = Network(options.players, options.channels, options.blocks)
    state = dict(round=0, steps=0, games=0, positions=0, seconds=0.0, elo=0.0)
    saved = None
    if save_file.exists():
        saved = torch.load(save_file, map_location="cpu", weights_only=True)
        if saved["settings"]["players"] != options.players:
            raise SystemExit(f"{run.folder} is a run with {saved['settings']['players']} players")
        network = Network(**saved["settings"])
        network.load_state_dict(saved["network"])
        state = saved["state"]
        print(f"Continuing after round {state['round']}")
    network.to(DEVICE)
    best = copy.deepcopy(network).eval()
    optimizer = torch.optim.AdamW(network.parameters(), lr=1e-3, weight_decay=1e-4)
    if saved:
        best.load_state_dict(saved["best"])
        optimizer.load_state_dict(saved["optimizer"])
    run.trim_metrics(state["round"])

    dashboard.start(options.port)
    print(f"Training on {DEVICE}. Stop with Ctrl+C.")

    random = np.random.default_rng()
    seed = int(random.integers(2**31))
    pools = {size: game.GamePool(pool_settings(options, size, seed=seed + 100000*size)) for size in SIZES}
    buffers = {size: Buffer(options.buffer) for size in SIZES}

    def finished():
        return (options.rounds and state["round"] >= options.rounds
                or options.minutes and time.time() - started > 60*options.minutes)

    try:
        while not finished():
            round_start = time.time()
            state["round"] += 1
            status = dict(round=state["round"], games=state["games"], positions=state["positions"],
                          seconds=state["seconds"], elo=state["elo"], device=DEVICE)

            results, added, speed = self_play(options, pools, buffers, network, run, status)
            for group in optimizer.param_groups:
                group["lr"] = 1e-3/(1 + state["steps"]/20000)
            steps = int(added*options.reuse/options.batch)
            policy_loss, value_loss = train(options, network, optimizer, buffers, steps, random, run, status)
            network.eval()

            played = [result for group in results.values() for result in group]
            state["steps"] += steps
            state["games"] += len(played)
            state["positions"] += added
            metrics = dict(round=state["round"], games=state["games"], positions=state["positions"],
                           policy_loss=policy_loss, value_loss=value_loss, speed=speed)
            for size, group in results.items():
                if group:
                    metrics[f"length{size}"] = float(np.mean([len(result.moves) for result in group]))
                    metrics[f"draws{size}"] = float(np.mean([result.winner < 0 for result in group]))
            if played:
                run.write("game.json", dict(round=state["round"], **describe_game(played[-1], options.players)))

            if state["round"] % options.match_every == 0:
                # Two networks share the seats: every other player is the new one
                opponents = [("best", 1), ("bot", game.BOT)]
                for number, (opponent, evaluator) in enumerate(opponents):
                    scores = []
                    for i, size in enumerate(SIZES):
                        phase = "Test match against " + ("the best version" if opponent == "best" else "the bot")
                        def progress(share):
                            run.status(phase, (i + share)/len(SIZES), **status)
                        evaluators = [0, evaluator]*(options.players//2)
                        scores.append(play_match(options, [network, best], evaluators, size,
                                                 1000*state["round"] + number, progress))
                        metrics[f"{opponent}_score{size}"] = scores[-1]
                    if opponent == "best":
                        score = float(np.mean(scores))
                        metrics["elo"] = state["elo"] + elo_difference(score)
                        if score > 0.5:
                            state["elo"] = metrics["elo"]
                            best.load_state_dict(network.state_dict())
                            metrics["new_best"] = True
                            if export:
                                export.parent.mkdir(parents=True, exist_ok=True)
                                network.export(export)

            state["seconds"] += time.time() - round_start
            metrics["seconds"] = state["seconds"]
            temporary = save_file.with_suffix(".new")
            torch.save(dict(settings=network.settings, network=network.state_dict(), best=best.state_dict(),
                            optimizer=optimizer.state_dict(), state=state), temporary)
            temporary.replace(save_file)
            run.add_metrics(metrics)

            text = f"Round {state['round']}: {time.time() - round_start:.0f} s, {len(played)} games, " \
                   f"policy error {policy_loss:.3f}, value error {value_loss:.3f}"
            if "elo" in metrics:
                text += f", Elo {metrics['elo']:.0f}, bot " + "/".join(f"{metrics[f'bot_score{s}']:.0%}" for s in SIZES)
            print(text, flush=True)
    except KeyboardInterrupt:
        print("\nStopped. Start again to continue from the last finished round.")
    run.status("Stopped", 0, force=True, **{k: state[k] for k in ("round", "games", "positions", "seconds", "elo")},
               device=DEVICE)


if __name__ == "__main__":
    main()
