#!/usr/bin/env python3
"""Reproducible test-file generator (fixed seed).
usage: python3 gen.py mission|feed COUNT OUTFILE
Exactly one lexical error is planted in every 100th record."""
import random, sys

def mission(i, r):
    hhmm = f"{r.randrange(24):02d}:{r.randrange(60):02d}"
    batt = f"battery >= {r.randrange(20,100)}"
    wind = f"wind < {r.randrange(5,40)}"
    when = f"time <= {hhmm}"
    alt, msg, extra = str(r.randrange(121)), '"Deliver medicine"', ""
    if i % 100 == 0:                       # planted error, four kinds in turn
        k = (i // 100) % 4
        if   k == 1: when = "time <= 25:61"
        elif k == 2: msg = '"Battery low'
        elif k == 3: extra = " $"
        else:        alt = "121"
    act = (f"GOTO {r.uniform(8,13.5):.4f} {r.uniform(76,80.3):.4f} ALT {alt} LOG {msg}")
    if i % 7 == 0:
        act += " LAND"
    return f"MISSION run_{i} IF {batt} AND{extra} {wind} AND {when} THEN {act} ;\n"

def feed(i, r):
    serial = "".join(r.choice("0123456789ABCDEF") for _ in range(16))
    zone = f"NFZ-{r.choice(['TN','KA','KL','AP'])}-{r.randrange(10000):04d}"
    ts = (f"2026-{r.randrange(1,13):02d}-{r.randrange(1,29):02d}T"
          f"{r.randrange(24):02d}:{r.randrange(60):02d}:{r.randrange(60):02d}Z")
    if i % 100 == 0:
        k = (i // 100) % 3
        if   k == 1: serial = serial[:15]
        elif k == 2: zone = zone[:-2]
        else:        ts = ts[:5] + "13" + ts[7:]
    return f"{serial} {zone} {ts}\n"

kind, n, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
r = random.Random(2026)
with open(out, "w") as f:
    for i in range(1, n + 1):
        if i % 50 == 1:
            f.write(f"# depot batch starting at record {i}\n")
        f.write((mission if kind == "mission" else feed)(i, r))
