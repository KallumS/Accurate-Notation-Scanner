#!/usr/bin/env python3
"""Counts hairpins read against the engraver's own MusicXML: compare.py looks
at notes only.

    python3 tools/hairpins.py scanner folder-with-pdf-and-truth [--sample N] [--jobs 2] [--show 10]

A hairpin is right when its part, staff, kind, first beat and last beat all
are; --show lists the others. Bars whose notes were misread have their hairpins
misplaced too: those count as wrong. Scores where a bar was split or lost are
left out and counted apart. Leave out scores whose .mscx hides a hairpin
(<visible>0</visible>): it is in the truth and not on the page.
--dynamics counts p, f, sfz... instead (words in the same tag are never read).
"""
import argparse, collections, glob, os, random, subprocess, sys
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction as F


DYNAMICS = False   # --dynamics: count p, f, sfz... instead, by the same rules


def hairpins(root):
    """(part, staff, kind, first bar, beat, last bar, beat), beats in quarters. An end on a barline is the next bar's start."""
    out = []
    for p, part in enumerate(root.findall("part")):
        div, open_ = 1, {}
        for b, m in enumerate(part.findall("measure")):
            at = longest = F(0)
            here = []
            for x in m:
                if x.tag == "attributes" and x.find("divisions") is not None: div = int(x.find("divisions").text)
                elif x.tag == "note":
                    if x.find("chord") is None and x.find("grace") is None and x.find("duration") is not None: at += F(x.find("duration").text) / div
                elif x.tag == "backup": at -= F(x.find("duration").text) / div
                elif x.tag == "forward": at += F(x.find("duration").text) / div
                elif x.tag == "direction":
                    for d in x.iter("dynamics") if DYNAMICS else ():
                        o = x.find("offset")
                        for mark in d:
                            when = at + (F(o.text) / div if o is not None else 0)
                            out.append((p, int(x.findtext("staff", "1")), mark.text or mark.tag, b, when, b, when))
                    for w in x.iter("wedge") if not DYNAMICS else ():
                        o = x.find("offset")
                        here.append((at + (F(o.text) / div if o is not None else 0), int(x.findtext("staff", "1")), w.get("type"), w.get("number", "1")))
                longest = max(longest, at)
            for when, staff, kind, number in here:
                bar = b
                if kind in ("crescendo", "diminuendo"): open_[number] = (staff, kind, bar, when)
                elif kind == "stop" and number in open_:
                    s, k, b0, w0 = open_.pop(number)
                    if when >= longest: bar, when = b + 1, F(0)
                    out.append((p, s, k, b0, w0, bar, when))
    return out


def one(job):
    scanner, pdf = job
    try:
        got = ET.fromstring(subprocess.run([scanner, pdf, "--stdout", "-q"], capture_output=True, timeout=120).stdout)
        true = ET.parse(pdf[:-4] + ".truth.musicxml").getroot()
        read, want = hairpins(got), hairpins(true)
        bars = lambda r: [len(p.findall("measure")) for p in r.findall("part")]
        if bars(got) != bars(true): return pdf, None, len(want)
    except Exception as e:
        return pdf, None, str(e)
    return pdf, want, read


if __name__ == "__main__":
    a = argparse.ArgumentParser()
    a.add_argument("scanner"); a.add_argument("folder")
    a.add_argument("--sample", type=int, default=0); a.add_argument("--jobs", type=int, default=2); a.add_argument("--show", type=int, default=0)
    a.add_argument("--dynamics", action="store_true")
    a = a.parse_args()
    DYNAMICS = a.dynamics
    what = "dynamics" if DYNAMICS else "hairpins"
    pdfs = sorted(f for f in glob.glob(os.path.join(glob.escape(a.folder), "*.pdf")) if os.path.exists(f[:-4] + ".truth.musicxml"))
    if a.sample: pdfs = random.Random(1).sample(pdfs, min(a.sample, len(pdfs)))
    count, shown = collections.Counter(), 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for pdf, want, read in pool.map(one, [(a.scanner, p) for p in pdfs]):
            if want is None:
                count["failed" if isinstance(read, str) else "shifted"] += 1
                if not isinstance(read, str): count["shifted hairpins"] += read
                continue
            w, r = collections.Counter(want), collections.Counter(read)
            right = sum((w & r).values())
            count["files"] += 1; count["printed"] += len(want); count["read"] += len(read); count["right"] += right
            wrong, extra = list((w - r).elements()), list((r - w).elements())
            for x in wrong:   # what was wrong about it
                near = [y for y in extra if y[0] == x[0] and y[3:5] == x[3:5] and y[2] == x[2]] or [y for y in extra if y[0] == x[0] and y[5:] == x[5:] and y[2] == x[2]] or [y for y in extra if y[2:] == x[2:]]
                why = "not read"
                if near:
                    extra.remove(near[0])
                    why = "part" if near[0][0] != x[0] else "end" if near[0][3:5] == x[3:5] and near[0][5:] != x[5:] else "start" if near[0][3:5] != x[3:5] else "staff"
                count[why] += 1
                if shown < a.show:
                    shown += 1
                    f = lambda t: f"part {t[0]+1} staff {t[1]} {t[2]} bar {t[3]+1} beat {float(t[4])} to bar {t[5]+1} beat {float(t[6])}"
                    print(f"{os.path.basename(pdf)[-44:-4]}: {why}: {f(x)}" + (f"; read {f(near[0])}" if near else ""))
            count["not printed"] += len(extra)
    print(f"{count['files']} scores ({count['failed']} could not be compared): {count['printed']} {what} printed, {count['read']} read, {count['right']} exactly right"
          f" ({100*count['right']/max(1,count['printed']):.1f}% of those printed)")
    if count["shifted"]: print(f"  left out: {count['shifted']} scores with {count['shifted hairpins']} {what}, whose bars or parts were counted differently, so places cannot be compared")
    print("  wrong:", ", ".join(f"{k} {count[k]}" for k in ("not read", "start", "end", "staff", "part", "not printed")))
