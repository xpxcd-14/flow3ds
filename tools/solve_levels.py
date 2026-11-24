#!/usr/bin/env python3
import argparse
import glob
import os
import sys
import time


def parse_level(line):
    head = line.split("#", 1)[0]
    nums = [int(x) for x in head.replace(" ", "").split(",") if x != ""]
    w, h = nums[0], nums[1]
    flows = [((nums[i], nums[i + 1]), (nums[i + 2], nums[i + 3])) for i in range(2, len(nums), 4)]
    return w, h, flows


def parse_solution(text):
    return [[tuple(int(v) for v in cell.split(",")) for cell in part.split(";") if cell]
            for part in text.split("|")]


def verify(w, h, flows, sol):
    if len(sol) != len(flows):
        return False
    seen = set()
    for (a, b), path in zip(flows, sol):
        if len(path) < 2 or {path[0], path[-1]} != {a, b}:
            return False
        for i, (x, y) in enumerate(path):
            if not (0 <= x < w and 0 <= y < h) or (x, y) in seen:
                return False
            seen.add((x, y))
            if i and abs(x - path[i - 1][0]) + abs(y - path[i - 1][1]) != 1:
                return False
    return len(seen) == w * h


class Timeout(Exception):
    pass


def solve(w, h, flows, timeout):
    import random

    n = w * h
    nbrs = []
    for i in range(n):
        x, y = i % w, i // w
        nbrs.append([yy * w + xx for xx, yy in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
                     if 0 <= xx < w and 0 <= yy < h])
    k_n = len(flows)
    end_a = [fa[1] * w + fa[0] for fa, _ in flows]
    end_b = [fb[1] * w + fb[0] for _, fb in flows]
    rng = random.Random(12345)
    deadline = time.time() + timeout

    class Restart(Exception):
        pass

    def attempt(node_limit, randomize):
        own = [-1] * n
        for k in range(k_n):
            own[end_a[k]] = k
            own[end_b[k]] = k
        head = end_a[:]
        done = [False] * k_n
        path = [[end_a[k]] for k in range(k_n)]
        nodes = [0]

        def feasible(changed):
            term = set()
            for k in range(k_n):
                if not done[k]:
                    term.add(head[k])
                    term.add(end_b[k])
            cand = set(changed)
            for c in changed:
                cand.update(nbrs[c])
            for c in cand:
                if own[c] == -1:
                    cnt = 0
                    for m in nbrs[c]:
                        if own[m] == -1 or m in term:
                            cnt += 1
                    if cnt < 2:
                        return False
            comp = {}
            ncomp = 0
            for c in range(n):
                if own[c] == -1 and c not in comp:
                    stack = [c]
                    comp[c] = ncomp
                    while stack:
                        u = stack.pop()
                        for m in nbrs[u]:
                            if own[m] == -1 and m not in comp:
                                comp[m] = ncomp
                                stack.append(m)
                    ncomp += 1
            touched = set()
            for k in range(k_n):
                if done[k]:
                    continue
                hc = {comp[m] for m in nbrs[head[k]] if own[m] == -1}
                tc = {comp[m] for m in nbrs[end_b[k]] if own[m] == -1}
                touched |= hc | tc
                if end_b[k] in nbrs[head[k]]:
                    continue
                if not (hc & tc):
                    return False
            return len(touched) == ncomp

        def rec(changed):
            nodes[0] += 1
            if nodes[0] > node_limit:
                raise Restart()
            if (nodes[0] & 63) == 0 and time.time() > deadline:
                raise Timeout()
            best_k, best_moves = -1, None
            order = list(range(k_n))
            if randomize:
                rng.shuffle(order)
            for k in order:
                if done[k]:
                    continue
                moves = [m for m in nbrs[head[k]] if own[m] == -1 or m == end_b[k]]
                if not moves:
                    return False
                if best_moves is None or len(moves) < len(best_moves):
                    best_k, best_moves = k, moves
            if best_k < 0:
                return all(o != -1 for o in own)
            k = best_k
            if randomize:
                rng.shuffle(best_moves)
            for m in best_moves:
                prev = head[k]
                finishing = (m == end_b[k])
                if finishing:
                    done[k] = True
                else:
                    own[m] = k
                head[k] = m
                path[k].append(m)
                if feasible([prev, m]) and rec([prev, m]):
                    return True
                path[k].pop()
                head[k] = prev
                if finishing:
                    done[k] = False
                else:
                    own[m] = -1
            return False

        if rec([]):
            return [[(c % w, c // w) for c in p] for p in path]
        return None

    limit, first = 4000, True
    try:
        while True:
            try:
                sol = attempt(limit, randomize=not first)
                if sol is not None:
                    return sol
                if first:
                    return None 
                return None
            except Restart:
                first = False
                limit = int(limit * 1.3)
    except Timeout:
        return None


def fmt_solution(sol):
    return "|".join(";".join(f"{x},{y}" for x, y in p) for p in sol)


def process(path, timeout, check_only):
    with open(path, encoding="utf-8") as f:
        lines = f.read().split("\n")
    out, solved, kept, failed, bad = [], 0, 0, 0, 0
    t0 = time.time()
    for line in lines:
        s = line.strip()
        if not s or s.startswith("#") or s.startswith("@"):
            out.append(line)
            continue
        w, h, flows = parse_level(s)
        if "#" in s:
            if not verify(w, h, flows, parse_solution(s.split("#", 1)[1])):
                bad += 1
            kept += 1
            out.append(line)
            continue
        if check_only:
            out.append(line)
            continue
        sol = solve(w, h, flows, timeout)
        if sol and verify(w, h, flows, sol):
            out.append(s + "#" + fmt_solution(sol))
            solved += 1
        else:
            out.append(line)
            failed += 1
    if not check_only and (solved or failed):
        with open(path, "w", encoding="utf-8") as f:
            f.write("\n".join(out))
    msg = f"{os.path.basename(path)}: {kept} ya tenían solución"
    if bad:
        msg += f" ({bad} INVÁLIDAS)"
    if not check_only:
        msg += f", {solved} resueltos, {failed} sin resolver  [{time.time() - t0:.1f}s]"
    print(msg)
    return failed + bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--timeout", type=float, default=30.0, help="segundos máximos por nivel (def. 30)")
    ap.add_argument("--check", action="store_true", help="solo verificar soluciones existentes")
    args = ap.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    files = args.files or sorted(glob.glob(os.path.join(root, "romfs", "packs", "*.txt")))
    problems = sum(process(f, args.timeout, args.check) for f in files)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
