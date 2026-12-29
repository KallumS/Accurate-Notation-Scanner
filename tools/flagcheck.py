#!/usr/bin/env python3
"""For each piece read in corpus-out: are the bars that differ from the truth
among the bars the reader marked? Prints the bars that are wrong with no mark
on them - the silent errors - and the rates (tools/marks.py).

    python3 tools/flagcheck.py corpus-out musescore
"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from marks import coverage, report_lines

root, eng = sys.argv[1], sys.argv[2]
here = os.path.dirname(os.path.abspath(__file__))


def check(f):
    name = f[:-len(".read.musicxml")]
    for truth in (os.path.join(root, eng, name + ".truth.musicxml"), os.path.join(root, "src", name + ".musicxml"),
                  os.path.join(root, "random", name + ".musicxml")):
        if os.path.exists(truth):
            break
    r = subprocess.run([sys.executable, os.path.join(here, "compare.py"), truth, os.path.join(root, eng, f), "--json"],
                       capture_output=True, text=True)
    try:
        res = json.loads(r.stdout)
    except Exception:
        return name, None
    with open(os.path.join(root, eng, name + ".report.json")) as fh:
        rep = json.load(fh)
    return name, dict(res, verdict=rep.get("verdict"), coverage=coverage(res, rep))


files = sorted(f for f in os.listdir(os.path.join(root, eng)) if f.endswith(".read.musicxml"))
rows = []
with ThreadPoolExecutor(4) as ex:
    for name, row in ex.map(check, files):
        if row is None:
            print(f"{name}: could not be compared")
            continue
        rows.append(row)
        if row["coverage"]["silent_bars"]:
            print(f"{name}: wrong with no mark, as staff:bar", " ".join(f"{s}:{b}" for s, b in row["coverage"]["silent_bars"][:12]))
print("\n".join(report_lines(rows)))
