#!/usr/bin/env python3
"""Compares two MusicXML files note by note: the truth and what was read.

    python3 tools/compare.py truth.musicxml read.musicxml [--verbose]

For every part and bar it lists each note and rest as
(onset, pitch or "rest", duration, tie) and counts what matches. Voices and
beaming are not compared (they are notation choices); pitches with their
spelling, rhythms, ties, bar lines-up and onsets are. Prints one line:

    notes 412/412 matched (100.00%), 0 extra (precision 100.00%), bars 40/40 identical

"matched" is recall: the share of what was printed that was read. Notes that
were not printed (extra) do not lower it; they lower the precision.

and with --json, a machine-readable summary.
"""
import json, re, sys, warnings
from collections import Counter
warnings.filterwarnings("ignore")
from music21 import converter, note, chord, stream, harmony


def events(path):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    # Chord symbols are not compared, and music21 stops at some analysts' labels.
    text = re.sub(r"<harmony\b.*?</harmony>", "", text, flags=re.S)
    # A rest that fills its bar is as long as the file says: music21 would stretch
    # it to the time signature, also in a pickup (0023).
    text = re.sub(r'<rest\b[^>]*\bmeasure="yes"[^>]*?(/?)>', r"<rest\1>", text)
    # The old sign of a natural and a sharp together is a sharp; music21 makes it a natural (0036).
    text = re.sub(r"(<accidental\b[^>]*>)natural-(sharp|flat)(</accidental>)", r"\1\2\3", text)
    s = converter.parse(text, format="musicxml")
    parts = []
    for p in s.parts:
        bars = []
        for m in p.getElementsByClass(stream.Measure):
            items, hidden, printed = Counter(), [], set()
            for el in m.recurse().notesAndRests:
                if el.duration.isGrace or isinstance(el, harmony.Harmony):
                    continue
                off = round(float(el.getOffsetInHierarchy(m)), 4)
                dur = round(float(el.duration.quarterLength), 4)
                if isinstance(el, note.Rest):
                    if el.style.hideObjectOnPrint or getattr(el, "hideObjectOnPrint", False):
                        continue
                    items[(off, "rest", dur, "")] += 1
                    continue
                pitches = el.pitches
                members = [el] if isinstance(el, note.Note) else list(getattr(el, "notes", []))
                for i, pt in enumerate(pitches):
                    tie = ""
                    t = el.tie if isinstance(el, note.Note) else (el[i].tie if isinstance(el, chord.Chord) else None)
                    if t is not None:
                        tie = t.type
                    if i < len(members) and members[i].style.hideObjectOnPrint:
                        if "up" in (el.stemDirection, members[i].stemDirection) or "down" in (el.stemDirection, members[i].stemDirection):
                            hidden.append((off, pt.nameWithOctave, dur, tie))
                        continue
                    printed.add((off, pt.nameWithOctave))
                    items[(off, pt.nameWithOctave, dur, tie)] += 1
            # A note the file says is not printed (a trill or a harmonic written out for playing) is not
            # on the page: left out, as such rests are. One whose stem is printed, at the place of another
            # voice's printed note, is there: one head, and a stem for each (0037).
            for h in hidden:
                if h[:2] in printed:
                    items[h] += 1
            bars.append(items)
        parts.append(bars)
    return parts


def line_up(T, R):
    """Pairs the bars of two readings, all parts together: (bar in T or None, bar in R or None).

    Of all the ways to put them side by side in order, the one with the fewest notes
    missing or extra. A bar of music is one bar in every part, so the parts decide
    together; one that is alone here and there (repeated music) is not mistaken for
    its double (0023).
    """
    parts = max(len(T), len(R))
    n, m = (max((len(p) for p in X), default=0) for X in (T, R))
    numbers = {}

    def column(X, b):
        return tuple(X[p][b] if p < len(X) and b < len(X[p]) else Counter() for p in range(parts))
    A, B = [column(T, i) for i in range(n)], [column(R, j) for j in range(m)]

    def name(col):      # equal bars get the same number
        return numbers.setdefault(tuple(tuple(sorted(c.items())) for c in col), len(numbers))
    a, b = [name(c) for c in A], [name(c) for c in B]
    known = {}

    def cost(i, j):
        if a[i] == b[j]:
            return 0
        k = (a[i], b[j])
        if k not in known:
            known[k] = sum(sum((x - y).values()) + sum((y - x).values()) for x, y in zip(A[i], B[j]))
        return known[k]
    alone_a, alone_b = [0.5 + sum(sum(x.values()) for x in c) for c in A], [0.5 + sum(sum(x.values()) for x in c) for c in B]
    # Bars never drift further apart than this.
    reach = abs(n - m) + 40
    far = float("inf")
    best = [{} for _ in range(n + 1)]
    best[0] = {0: (0, None)}
    for j in range(1, min(m, reach) + 1):
        best[0][j] = (best[0][j - 1][0] + alone_b[j - 1], "b")
    for i in range(1, n + 1):
        up, row = best[i - 1], best[i]
        for j in range(max(0, i - reach), min(m, i + reach) + 1):
            c = [(up[j - 1][0] + cost(i - 1, j - 1), 0, "both")] if j > 0 and j - 1 in up else []
            if j in up:
                c.append((up[j][0] + alone_a[i - 1], 1, "a"))
            if j - 1 in row:
                c.append((row[j - 1][0] + alone_b[j - 1], 2, "b"))
            v = min(c) if c else (far, 0, None)
            row[j] = (v[0], v[2])
    pairs, i, j = [], n, m
    while i or j:
        how = best[i][j][1]
        i, j = i - (how != "b"), j - (how != "a")
        pairs.append((i if how != "b" else None, j if how != "a" else None))
    return pairs[::-1]


def main():
    truth, read = sys.argv[1], sys.argv[2]
    verbose = "--verbose" in sys.argv
    T, R = events(truth), events(read)
    total = matched = extra = 0
    bars_total = bars_same = 0
    bar_list = []       # every bar: its staff, its number in each file (1-based, or None), whether it is right
    problems = []
    if len(T) != len(R):
        problems.append(f"parts: truth {len(T)}, read {len(R)}")
    # Line the bars up first, so one bar too many or too few counts once.
    lined = line_up(T, R)
    for pi in range(max(len(T), len(R))):
        tp = T[pi] if pi < len(T) else []
        rp = R[pi] if pi < len(R) else []
        if len(tp) != len(rp):
            problems.append(f"part {pi+1}: truth {len(tp)} bars, read {len(rp)}")
        pairs = [(i if i is not None and i < len(tp) else None, j if j is not None and j < len(rp) else None) for i, j in lined]
        for ti, ri in pairs:
            if ti is None and ri is None:
                continue
            bi = ti if ti is not None else ri
            tb = tp[ti] if ti is not None else Counter()
            rb = rp[ri] if ri is not None else Counter()
            n = sum(tb.values())
            ok = sum((tb & rb).values())
            total += n
            matched += ok
            extra += sum((rb - tb).values())
            bars_total += 1
            bar_list.append({"staff": pi + 1, "truth": None if ti is None else ti + 1, "read": None if ri is None else ri + 1,
                             "same": ti is not None and ri is not None and tb == rb})
            if bar_list[-1]["same"]:
                bars_same += 1
            elif verbose:
                problems.append(f"part {pi+1} bar {bi+1}: missing {sorted((tb - rb).elements())} extra {sorted((rb - tb).elements())}")
    pct = 100.0 * matched / total if total else 100.0
    precision = 100.0 * matched / (matched + extra) if matched + extra else 100.0
    line = f"notes {matched}/{total} matched ({pct:.2f}%), {extra} extra (precision {precision:.2f}%), bars {bars_same}/{bars_total} identical"
    if "--json" in sys.argv:
        print(json.dumps({"matched": matched, "total": total, "extra": extra, "bars_same": bars_same, "bars": bars_total, "problems": problems,
                          "exact": bars_same == bars_total and len(T) == len(R), "bar_list": bar_list}))
    else:
        print(line)
        for p in problems[:40]:
            print("  " + p)


if __name__ == "__main__":
    main()
