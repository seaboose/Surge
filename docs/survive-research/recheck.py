"""Recompute the paired results and fixed classifications from AI-only summary rows."""
from pathlib import Path
import csv
import json
from math import dist
from statistics import median

ROOT = Path(__file__).resolve().parent
ARMS = ("baseline", "aim", "shield", "move", "combined")
SEEDS = {110183, 123457, 140221, 158731, 171251, 195991}
FIELDS = ("moving", "turns", "requests", "abilities")


def classify(row, means):
    if set(means) != {"human", "policy"} or any(
            len(v) != 4 or not all(0 <= x <= 1 for x in v) for v in means.values()):
        raise ValueError("Expected two four-element class means")
    features = [float(row[key]) for key in FIELDS]
    if not all(0 <= f <= 1 for f in features):
        raise ValueError("Behavior fraction outside [0,1]")
    margin = dist(features, means["human"]) - dist(features, means["policy"])
    return "abstain" if abs(margin) <= 1e-12 else "policy" if margin > 0 else "human"


def validate(row):
    ticks = int(row["ticks"])
    if not 1 <= ticks <= 3600 or int(row["damage"]) < 0:
        raise ValueError("Unexpected duration or damage")
    if not (0 <= int(row["bolt_hits"]) <= int(row["bolts"]) <= ticks and
            0 <= int(row["blocks"]) <= int(row["shields"]) <= ticks):
        raise ValueError("Impossible hits or blocks")
    if any((row[k] != "") != (ticks >= 420) for k in FIELDS):
        raise ValueError("Only complete observation windows can be classified")


def summarize(rows, means):
    pairs = {(int(row["seed"]), row["arm"]): row for row in rows}
    seeds = sorted({key[0] for key in pairs})
    if (set(seeds) != SEEDS or len(rows) != len(pairs) or
            set(pairs) != {(seed, arm) for seed in seeds for arm in ARMS}):
        raise ValueError("Expected five conditions on the same six seeds")
    for row in rows:
        validate(row)
    for arm in ARMS:
        delta, seconds, labels = [], [], []
        hits = casts = shields = blocks = 0
        for seed in seeds:
            base, row = pairs[seed, "baseline"], pairs[seed, arm]
            delta.append(int(row["damage"]) - int(base["damage"]))
            seconds.append((int(row["ticks"]) - int(base["ticks"])) / 60)
            hits += int(row["bolt_hits"])
            casts += int(row["bolts"])
            shields += int(row["shields"])
            blocks += int(row["blocks"])
            if int(row["ticks"]) >= 420:
                labels.append(classify(row, means))
        yield (arm, median(delta), round(median(seconds), 3), f"{hits}/{casts}",
               f"{blocks}/{shields}" if shields else "-", f"{labels.count('policy')}/{len(labels)}")


if __name__ == "__main__":
    means = json.loads((ROOT / "means.json").read_text(encoding="utf-8"))
    with (ROOT / "rounds.csv").open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    print("Condition   Damage change   Seconds change   Bolt hits   Blocks    AI labels")
    for arm, damage, seconds, bolts, blocks, ai in summarize(rows, means):
        print(f"{arm:<10} {damage:>14g} {seconds:>16g} {bolts:>11} {blocks:>8} {ai:>12}")
