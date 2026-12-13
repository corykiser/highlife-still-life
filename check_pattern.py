#!/usr/bin/env python3
"""Independent checker for the still-life patterns in patterns/.

Usage: check_pattern.py <file.rle> <n> <expected count> [more triples ...]

Parses the RLE file, checks that the pattern fits in an n x n box, counts its
live cells, and applies one generation of the rule named in the RLE header
(B.../S...) on a grid padded with dead cells, so cells outside the box are
checked for births too. Shares no code with still.c / still2.c.
"""
import re
import sys


def parse_rle(path):
    header = None
    body = ""
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if header is None:
            header = line
        else:
            body += line
    m = re.match(r"x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)\s*,\s*rule\s*=\s*B(\d*)/S(\d*)$", header)
    if not m:
        raise ValueError("bad RLE header: " + header)
    w, h = int(m.group(1)), int(m.group(2))
    birth = {int(c) for c in m.group(3)}
    survive = {int(c) for c in m.group(4)}
    live = set()
    x = y = 0
    for cnt, tag in re.findall(r"(\d*)([bo$!])", body):
        k = int(cnt) if cnt else 1
        if tag == "b":
            x += k
        elif tag == "o":
            live.update((x + i, y) for i in range(k))
            x += k
        elif tag == "$":
            y += k
            x = 0
        else:
            break
    return w, h, birth, survive, live


def step(live, birth, survive):
    counts = {}
    for (x, y) in live:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if dx or dy:
                    counts[(x + dx, y + dy)] = counts.get((x + dx, y + dy), 0) + 1
    nxt = {c for c, k in counts.items() if c not in live and k in birth}
    nxt |= {c for c in live if counts.get(c, 0) in survive}
    return nxt


def check(path, n, expected):
    w, h, birth, survive, live = parse_rle(path)
    errors = []
    if w > n or h > n:
        errors.append("header box %dx%d larger than %dx%d" % (w, h, n, n))
    if any(not (0 <= x < n and 0 <= y < n) for x, y in live):
        errors.append("cells outside the %dx%d box" % (n, n))
    if len(live) != expected:
        errors.append("count %d, expected %d" % (len(live), expected))
    if step(live, birth, survive) != live:
        errors.append("not stable")
    rule = "B%s/S%s" % ("".join(map(str, sorted(birth))), "".join(map(str, sorted(survive))))
    print("%s  %s: %s, n=%d, %d cells, rule %s" % ("OK  " if not errors else "FAIL", path,
          "stable" if "not stable" not in errors else "NOT STABLE", n, len(live), rule)
          + ("" if not errors else "  [" + "; ".join(errors) + "]"))
    return not errors


if __name__ == "__main__":
    args = sys.argv[1:]
    if not args or len(args) % 3:
        sys.exit(__doc__)
    ok = True
    for i in range(0, len(args), 3):
        ok &= check(args[i], int(args[i + 1]), int(args[i + 2]))
    sys.exit(0 if ok else 1)
