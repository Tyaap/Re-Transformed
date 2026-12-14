"""Compares render_bench runs part by part: the frames of each kept run (build\\tests\\bench\\<label>_run<n>.csv) are
put in bins of the first car's race distance (-Bin metres), and each side's mean frame time per bin is compared, so a
run that was slow all race and one that was slow in one place can be told apart:

    python tests\\bench_compare.py --a race_head_1 race_head_2 --b race_moot_1 race_moot_2 [--bin 500] [--column mainMs]

A label without "_run" means its run 1. Prints each bin's mean per side and B's change, then the median change over
the bins (less moved by one slow stretch than the whole-race mean) and the whole-race means."""
import argparse
import csv
import os
import statistics

BENCH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "tests", "bench")


def load(label, column, size):
    name = label if "_run" in label else label + "_run1"
    path = name if name.endswith(".csv") else os.path.join(BENCH, name + ".csv")
    sums = {}
    total = []
    with open(path, newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            if row.get("bench") != "1":
                continue
            value = float(row[column])
            if value < 0:
                continue
            key = int(float(row["mark"]) // size)
            s = sums.setdefault(key, [0.0, 0])
            s[0] += value
            s[1] += 1
            total.append(value)
    if not total:
        raise SystemExit(f"{label}: no bench rows with {column} (the run did not reach the window)")
    return {k: v[0] / v[1] for k, v in sums.items() if v[1] >= 20}, statistics.fmean(total)


def side(labels, column, size):
    runs = [load(label, column, size) for label in labels]
    keys = set.intersection(*(set(r[0]) for r in runs))
    return {k: statistics.fmean(r[0][k] for r in runs) for k in keys}, [r[1] for r in runs]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--a", nargs="+", required=True)
    parser.add_argument("--b", nargs="+", required=True)
    parser.add_argument("--bin", type=float, default=500.0)
    parser.add_argument("--column", default="mainMs")
    args = parser.parse_args()
    a, a_total = side(args.a, args.column, args.bin)
    b, b_total = side(args.b, args.column, args.bin)
    changes = []
    print(f"{'from m':>8} {'A ' + args.column:>12} {'B ' + args.column:>12} {'B change':>9}")
    for k in sorted(set(a) & set(b)):
        change = (b[k] / a[k] - 1.0) * 100.0
        changes.append(change)
        print(f"{k * args.bin:8.0f} {a[k]:12.3f} {b[k]:12.3f} {change:+8.1f}%")
    if changes:
        print(f"median change over {len(changes)} bins: {statistics.median(changes):+.1f}% (negative: B faster)")
    else:
        print("no bin common to A and B")
    for name, totals in (("A", a_total), ("B", b_total)):
        print(f"{name} whole race {args.column}: " + ", ".join(f"{t:.3f}" for t in totals))


if __name__ == "__main__":
    main()
