#!/usr/bin/env python3
"""Median scanning time over 15 runs (-q mode).  usage: python3 bench.py BUILD_DIR"""
import subprocess, re, statistics, json, sys, os
B = sys.argv[1]
exes = {"v1":"dscan","v2":"dscan2","v2_Cf":"dscan2_full","v2_CF":"dscan2_fast","hand":"hscan"}
res = {}
for kind in ("m","f"):
    for n in (100,1000,10000,100000):
        path = f"{B}/data/{kind}{n}.ds"
        for name, exe in exes.items():
            if not os.path.exists(f"{B}/{exe}"): continue
            times = []
            for _ in range(15):
                out = subprocess.run([f"{B}/{exe}","-q",path],capture_output=True,text=True).stdout
                d = dict(re.findall(r"(\w+)=([\d.]+)", out))
                times.append(float(d["time_ms"]))
            res[f"{kind}{n}_{name}"] = dict(lines=int(d["lines"]), tokens=int(d["tokens"]),
                errors=int(d["errors"]), ms=statistics.median(times),
                lo=min(times), hi=max(times), bytes=os.path.getsize(path))
json.dump(res, open(f"{B}/bench.json","w"), indent=1)
for k,v in res.items():
    print(f"{k:16s} lines={v['lines']:7d} tokens={v['tokens']:8d} errors={v['errors']:6d} median_ms={v['ms']:.3f}")
