#!/usr/bin/env python3
"""Writes a random but repeatable replay file: LIMIT and CANCEL lines (see README, "Replay")."""

import argparse
import random


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--events", type=int, required=True, help="number of lines to write")
    parser.add_argument("--seed", type=int, default=1, help="same seed, same file")
    parser.add_argument("--cancels", type=float, default=0.3, help="fraction of cancels, 0 to 1")
    parser.add_argument("--out", required=True, help="path of the file to write")
    args = parser.parse_args()
    if args.events < 0:
        parser.error("--events must be 0 or more")
    if not 0 <= args.cancels <= 1:
        parser.error("--cancels must be between 0 and 1")
    return args


def remove_random(live, rng):
    """Removes a random ID from live and returns it, in O(1): swap with the last one, then pop."""
    i = rng.randrange(max(0, len(live) - 200), len(live))
    live[i], live[-1] = live[-1], live[i]
    return live.pop()


def generate(events, cancel_fraction, rng):
    """Yields one line per event."""
    live = []  # IDs sent and not yet cancelled; some may already be filled
    next_id = 1
    middle = 10_000  # cents; drifts up or down as we go

    for _ in range(events):
        if live and rng.random() < cancel_fraction:
            yield f"CANCEL {remove_random(live, rng)}\n"
            continue

        middle = max(1_000, middle + rng.choice((-1, 0, 1)))
        # Most orders rest up to 20 cents on their own side of the middle; those
        # up to 5 cents past it usually trade.
        distance = rng.randint(-5, 20)
        if rng.random() < 0.5:
            side, price = "BUY", middle - distance
        else:
            side, price = "SELL", middle + distance
        yield f"LIMIT {next_id} {side} {price} {rng.randint(1, 100)}\n"
        live.append(next_id)
        next_id += 1


def main():
    args = parse_args()
    rng = random.Random(args.seed)
    with open(args.out, "w", encoding="ascii") as out:
        out.writelines(generate(args.events, args.cancels, rng))


if __name__ == "__main__":
    main()
