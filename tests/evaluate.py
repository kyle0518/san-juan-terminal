"""Paired starting deals, one Expert in each seat. Only reads public CLI output."""
import argparse
import math
from pathlib import Path
import re
from statistics import mean, median
import subprocess


def match(binary, seed, players, expert, budget, opponent):
    args = [binary, "--demo", "--seed", str(seed), "--players", str(players),
            "--expert-seat", str(expert), "--difficulty", opponent,
            "--rollouts", str(budget), "--ai-stats"]
    output = subprocess.run(args, text=True, capture_output=True, timeout=30, check=True).stdout
    scores = {}
    for seat, built, vp, hand, goods in re.findall(
            r"Player (\d+): buildings=(\d+) points=(\d+) hand=(\d+) goods=(\d+)", output):
        scores[int(seat)] = int(vp), int(hand) + int(goods)
    if len(scores) != players or "buildings=12 " not in output:
        raise RuntimeError(f"Incomplete game: {args}")
    best = max(scores.values())
    winners = [seat for seat, result in scores.items() if result == best]
    if "Winner(s): " + " ".join(map(str, winners)) + "\n" not in output:
        raise RuntimeError(f"Incorrect winner: {args}")
    margin = scores[expert][0] - max(result[0] for i, result in scores.items() if i != expert)
    times = []
    for seat, count, simulations, elapsed in re.findall(
            r"Search P(\d+) \w+ candidates=(\d+) rollouts=(\d+) ms=([\d.]+)", output):
        expected = int(count) * budget if int(count) > 1 else 0
        if int(seat) != expert or not 1 <= int(count) <= 10 or int(simulations) != expected:
            raise RuntimeError(f"Unexpected search budget: {args}")
        if expected:
            times.append(float(elapsed))
    if not times:
        raise RuntimeError(f"No measured search: {args}")
    return (1 / len(winners) if expert in winners else 0), margin, times


def evaluate(args, players, opponent):
    shares, margins, times = [], [], []
    for seed in range(args.start, args.start + args.seeds):
        for seat in range(1, players + 1):
            share, margin, elapsed = match(args.game.resolve(), seed, players, seat,
                                           args.rollouts, opponent)
            shares.append(share)
            margins.append(margin)
            times.extend(elapsed)
    times.sort()
    print(f"vs {opponent:8} players={players} games={len(shares)} "
          f"wins={shares.count(1)} shared={sum(0 < s < 1 for s in shares)} "
          f"share={mean(shares):.1%} VP-vs-best={mean(margins):+.2f} "
          f"decisions={len(times)} median={median(times):.3f}ms "
          f"p95={times[math.ceil(.95 * len(times)) - 1]:.3f}ms", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--seeds", type=int, default=40, help="number of distinct starting deals")
    parser.add_argument("--start", type=int, default=50000, help="first deal seed, inclusive")
    parser.add_argument("--players", type=int, choices=(2, 3, 4), nargs="+", default=(2, 3, 4))
    parser.add_argument("--against", choices=("normal", "tactical", "easy", "practice"),
                        nargs="+", default=("normal", "tactical"))
    parser.add_argument("--rollouts", type=int, default=12)
    args = parser.parse_args()
    if args.seeds < 1 or args.start < 0 or args.start + args.seeds > 2**32:
        parser.error("Use a positive seed count in the uint32 range.")
    if not 1 <= args.rollouts <= 64:
        parser.error("--rollouts must be between 1 and 64")
    print(f"Seeds {args.start}..{args.start + args.seeds - 1}; "
          f"{args.rollouts} rollouts/candidate; all seats rotated", flush=True)
    for opponent in args.against:
        for players in args.players:
            evaluate(args, players, opponent)


if __name__ == "__main__":
    main()
