#!/usr/bin/env python3
import math
import os
import random
import sys

INTRO = ("Intro", (25, 175, 25))
MANIAS = ("Manias", (240, 15, 15))

PACKS = [
    ("pack01_classic.txt",  "Classic Pack", INTRO,  [(n, 30) for n in range(5, 10)]),
    ("pack02_bonus.txt",    "Bonus Pack",   INTRO,  [(n, 30) for n in range(5, 10)]),
    ("pack03_mania5.txt",   "5x5 Mania",    MANIAS, [(5, 150)]),
    ("pack03_mania6.txt",   "6x6 Mania",    MANIAS, [(6, 150)]),
    ("pack04_mania7.txt",   "7x7 Mania",    MANIAS, [(7, 150)]),
    ("pack05_mania8.txt",   "8x8 Mania",    MANIAS, [(8, 150)]),
    ("pack06_mania9.txt",   "9x9 Mania",    MANIAS, [(9, 150)]),
]
MIN_SEG = 3
TURN_TEMP = 0.9


def count_turns(p):
    return sum((b[0] - a[0], b[1] - a[1]) != (d[0] - b[0], d[1] - b[1]) for a, b, d in zip(p, p[1:], p[2:]))


def color_range(n):
    return (n - 1, n + 1) if n == 9 else (n - 1, n)


def hamiltonian_path(n, rng):
    path = []
    for y in range(n):
        xs = range(n) if y % 2 == 0 else range(n - 1, -1, -1)
        path.extend((x, y) for x in xs)
    cur = count_turns(path)
    for _ in range(25 * n * n):
        if rng.random() < 0.5:
            path.reverse()
        hx, hy = path[-1]
        nbrs = [(hx + dx, hy + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
                if 0 <= hx + dx < n and 0 <= hy + dy < n]
        q = rng.choice(nbrs)
        j = path.index(q)
        if j >= len(path) - 2:
            continue
        new = path[:j + 1] + path[j + 1:][::-1]
        t = count_turns(new)
        if t <= cur or rng.random() < math.exp(-(t - cur) / TURN_TEMP):  # prefer straight paths
            path, cur = new, t
    return path


def cut_path(path, k, rng):
    n = len(path)
    remaining = n - k * MIN_SEG
    bars = sorted(rng.sample(range(remaining + k - 1), k - 1))
    parts, prev = [], -1
    for b in bars:
        parts.append(b - prev - 1)
        prev = b
    parts.append(remaining + k - 1 - prev - 1)
    segs, pos = [], 0
    for extra in parts:
        ln = MIN_SEG + extra
        segs.append(path[pos:pos + ln])
        pos += ln
    return segs


def too_winding(segs, n):
    tot = cnt = 0
    for s in segs:
        t = count_turns(s)
        tot += t
        cnt += max(len(s) - 2, 0)
        if len(s) >= 8 and t / (len(s) - 2) > 0.55:
            return True
    return tot / max(cnt, 1) > 0.18 + 1.5 / n


def make_level(n, rng):
    kmin, kmax = color_range(n)
    while True:
        segs = cut_path(hamiltonian_path(n, rng), rng.randint(kmin, kmax), rng)
        if any(abs(s[0][0] - s[-1][0]) + abs(s[0][1] - s[-1][1]) == 1 for s in segs):
            continue
        if too_winding(segs, n):
            continue
        rng.shuffle(segs)
        return segs


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = os.path.join(root, "romfs", "packs")
    os.makedirs(out_dir, exist_ok=True)

    seen = set() 
    for fname, title, (group, (r, g, b)), sections in PACKS:
        levels = []
        for n, count in sections:
            rng = random.Random(f"flowfree3ds:{fname}:{n}")
            got = 0
            while got < count:
                segs = make_level(n, rng)
                head = f"{n},{n}," + ",".join(
                    f"{s[0][0]},{s[0][1]},{s[-1][0]},{s[-1][1]}" for s in segs)
                if head in seen:
                    continue
                seen.add(head)
                sol = "|".join(";".join(f"{x},{y}" for x, y in s) for s in segs)
                levels.append(f"{head}#{sol}")
                got += 1
        with open(os.path.join(out_dir, fname), "w", encoding="utf-8") as f:
            f.write(f"@name {title}\n@group {group}\n@color {r},{g},{b}\n")
            f.write("\n".join(levels) + "\n")
        print(f"{fname}: {len(levels)} niveles ({group} / {title})")


if __name__ == "__main__":
    sys.exit(main())