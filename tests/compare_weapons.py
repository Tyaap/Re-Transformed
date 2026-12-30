# Not from the original game: do weapons fly the same at two tick rates? Reads SART_WEAPONLOG files (SartTestHooks.h:
# "<racing tick> <weapon> <type> <surface> <owner> <life left> <x> <y> <z> <the owner's speed> <its target> <metres to the
# next car ahead>" at each 60 Hz tick) and compares each weapon type's speed over the ground, climb and life, launch by launch.
#
#   python tests\compare_weapons.py 60hz_1.txt,60hz_2.txt 240hz_1.txt,240hz_2.txt
#
# Launches differ from run to run (the AI is not deterministic), so each value has its standard error: a difference
# is marked when it is over three times the two errors together and over 2 %.
import math
import sys

NAMES = {0: "rocket", 1: "rocket back", 3: "swarm bee", 4: "torpedo", 5: "torpedo back", 9: "straight rocket",
         10: "straight rocket back", 12: "ice cannon water", 14: "ice cannon air", 17: "blowfish", 18: "blowfish back",
         22: "boost", 23: "shield", 24: "mine", 26: "firework", 30: "blast", 32: "UFO", 34: "swarm", 36: "RC missile",
         38: "glove", 42: "explosion"}
AGES = [(0.25, 0.75), (0.75, 1.5), (1.5, 3.0), (3.0, 6.0)]


def launches(path):
    # a weapon is followed from tick to tick by its type, its owner and its place (its place in the list moves as others
    # end, and the age logged is the life left); its rows' ages are the seconds since its first
    flying = []
    done = []
    for line in open(path):
        part = line.split()
        if len(part) != 12:
            continue
        tick, kind, owner = int(part[0]), int(part[2]), int(part[4])
        x, y, z, speed = (float(v) for v in part[6:10])
        done += [f for f in flying if tick - f["rows"][-1][0] > 2]
        flying = [f for f in flying if tick - f["rows"][-1][0] <= 2]
        near, best = None, 20.0
        for f in flying:
            last = f["rows"][-1]
            if f["kind"] == kind and f["by"] == owner and last[0] < tick:
                away = math.dist(last[2:], (x, y, z))
                if away < best:
                    near, best = f, away
        if near is None:
            near = {"kind": kind, "by": owner, "owner": speed, "first": tick, "rows": []}
            flying.append(near)
        near["rows"].append((tick, (tick - near["first"]) / 60.0, x, y, z))
    return done  # (the ones still flying at the end have no life)


def measures(launch):
    rows = launch["rows"]
    out = {"life s": rows[-1][1], "owner m/s": launch["owner"]}
    for low, high in AGES:
        ground = climb = time = 0.0
        for a, b in zip(rows, rows[1:]):
            if not low <= a[1] < high:
                continue
            seconds = (b[0] - a[0]) / 60.0
            step = math.hypot(b[2] - a[2], b[4] - a[4])
            if seconds <= 0.0 or step > 20.0:  # (placed somewhere else, not flown)
                continue
            ground += step
            climb += abs(b[3] - a[3])
            time += seconds
        if time > (high - low) * 0.8:
            out["speed %.2g-%.2g s" % (low, high)] = ground / time
            out["climb %.2g-%.2g s" % (low, high)] = climb / time
    return out


def collect(paths):
    kinds = {}
    for path in paths.split(","):
        for launch in launches(path):
            if len(launch["rows"]) < 3:
                continue
            for name, value in measures(launch).items():
                kinds.setdefault(launch["kind"], {}).setdefault(name, []).append(value)
    return kinds


def mean(values):
    middle = sum(values) / len(values)
    spread = math.sqrt(sum((v - middle) ** 2 for v in values) / max(1, len(values) - 1))
    return middle, spread / math.sqrt(len(values))


base, fast = collect(sys.argv[1]), collect(sys.argv[2])
for kind in sorted(set(base) & set(fast)):
    print("%s (type %d)" % (NAMES.get(kind, "weapon"), kind))
    for name in base[kind]:
        if name not in fast[kind] or min(len(base[kind][name]), len(fast[kind][name])) < 3:
            continue
        a, ea = mean(base[kind][name])
        b, eb = mean(fast[kind][name])
        change = (b / a - 1.0) * 100.0 if abs(a) > 1e-3 else 0.0
        mark = "  <--" if abs(b - a) > 3.0 * math.hypot(ea, eb) and abs(change) > 2.0 else ""
        print("  %-16s %8.2f +-%-6.2f %8.2f +-%-6.2f %+6.1f %%  (%d, %d)%s" % (
            name, a, ea, b, eb, change, len(base[kind][name]), len(fast[kind][name]), mark))
