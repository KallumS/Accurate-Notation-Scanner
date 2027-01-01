"""How well the reader's marks cover its mistakes, for one piece: which bars
were wrong, and which of those the user was told about (decision 0002).

A wrong bar counts as marked only when the mark is on that bar of that part.
Marks on the bar before or after, or on another part, are counted apart
("near"): the user looking there may see the mistake, or may not.
"""


def staff_parts(report):
    """The report's part (1-based) for each staff in order, as compare.py
    counts them: music21 reads a piano's two staves as two parts."""
    out = []
    for i, staves in enumerate(report.get("staves", []), 1):
        out += [i] * staves
    return out


def coverage(result, report):
    """result: compare.py --json. report: notation-scan --report."""
    part_of = staff_parts(report)
    marked, whole_bars = set(), set()       # (part, bar); bars marked for every part
    for i in report.get("issues", []):
        if i["level"] == "info" or i["bar"] < 1:
            continue                        # bar 0: about a page, not a bar
        for b in range(i["bar"], i.get("lastBar", i["bar"]) + 1):   # one mark can name several bars (0037)
            if i["part"] >= 1:
                marked.add((i["part"], b))
            else:
                whole_bars.add(b)
    incomplete = bool(report.get("pagesMissing"))
    any_part = {b for _, b in marked} | whole_bars

    def part(staff):
        return part_of[staff - 1] if 0 < staff <= len(part_of) else None

    c = {"wrong": 0, "marked": 0, "near": 0, "silent": 0, "right": 0, "right_marked": 0, "silent_bars": []}
    for b in result["bar_list"]:
        p, read = part(b["staff"]), b["read"]
        here = read is not None and ((p, read) in marked or read in whole_bars)
        if b["same"]:
            c["right"] += 1
            c["right_marked"] += here
            continue
        c["wrong"] += 1
        if here or (read is None and incomplete):   # a bar on a page said to be missing
            c["marked"] += 1
            continue
        at = read if read is not None else b["truth"]
        if {at - 1, at, at + 1} & any_part:
            c["near"] += 1
        else:
            c["silent"] += 1
        c["silent_bars"].append([b["staff"], at])
    return c


def pct(a, b):
    return f"{100.0 * a / b:.2f}%" if b else "-"


def report_lines(rows):
    """The summary, from one dict per piece with compare.py's matched, total,
    extra and exact, the verdict, and coverage() under "coverage"."""
    s = lambda k: sum(r[k] for r in rows)
    c = lambda k: sum(r["coverage"][k] for r in rows)
    matched, total, extra = s("matched"), s("total"), s("extra")
    wrong, right = c("wrong"), c("right")
    unmarked = c("near") + c("silent")
    clean = [r for r in rows if r["verdict"] == "clean"]
    line = lambda name, a, b, what: f"  {name:22s}{pct(a, b):>9s}   {a} of {b} {what}"
    return [
        line("silent error rate", unmarked, wrong + right, "bars are wrong with no mark on them"),
        f"  {'':22s}{'':9s}   ({c('near')} of them beside a mark, or marked in another part; {c('silent')} nowhere near one)",
        line("wrong bars marked", c("marked"), wrong, "wrong bars"),
        line("false warnings", c("right_marked"), right, "right bars are marked"),
        line("recall", matched, total, "printed notes and rests were read"),
        line("precision", matched, matched + extra, "notes and rests written are right"),
        line("F1", 2 * matched, 2 * matched + (total - matched) + extra, "(recall and precision together)"),
        line("bars exactly right", right, wrong + right, "bars"),
        line("scores exactly right", sum(r["exact"] for r in rows), len(rows), "scores"),
        line("clean and exact", sum(r["exact"] for r in clean), len(clean), "scores that passed every check"),
    ]
