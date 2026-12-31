#!/usr/bin/env python3
"""Corrects what MuseScore 3 gets wrong in its own MusicXML, from the score it was made from.

    python3 tools/truth.py score.mscx exported.musicxml corrected.musicxml

The MusicXML MuseScore writes beside a PDF is the truth the reader is measured
against. For rests it is not always what MuseScore engraved (0023):

- A rest moved to the other staff of a piano is drawn there, and the score says
  so (staffMove). The export moves notes, but leaves such rests on their old staff.
- Where staves count in different time signatures at once, the export gives rests
  a stretched length: an "eighth" that lasts two thirds of an eighth. What follows
  in the bar is then late or early.

Only the score file is used, never what the reader read. A voice whose notes and
rests do not agree one by one between the two files is left as it is, and counted;
so is a whole piece (-1) whose parts or bars are not the same in number.
"""
import sys
import zipfile
import xml.etree.ElementTree as ET
from fractions import Fraction

VALUE = {"breve": 8, "whole": 4, "half": 2, "quarter": 1}
VALUE.update({n: Fraction(1, 2 ** (k + 1)) for k, n in enumerate(("eighth", "16th", "32nd", "64th", "128th", "256th"))})
GRACE = ("acciaccatura", "appoggiatura", "grace4", "grace8after", "grace16", "grace16after", "grace32", "grace32after")


def score_voices(mscx):
    """[part][staff in part][bar][voice] -> its chords and rests in order: None for a chord, or a rest's element"""
    if mscx.endswith(".mscz"):
        with zipfile.ZipFile(mscx) as z:
            score = ET.fromstring(z.read(next(n for n in z.namelist() if n.endswith(".mscx"))))
    else:
        score = ET.parse(mscx).getroot()
    score = score.find("Score") if score.find("Score") is not None else score
    staves = {s.get("id"): s for s in score.findall("Staff")}
    parts = []
    for part in score.findall("Part"):
        mine = []
        for s in part.findall("Staff"):
            bars = []
            for m in staves[s.get("id")].findall("Measure"):
                voices = [list(v) for v in m.findall("voice")]
                if not voices:      # MuseScore 2 writes the voice, as a track, on each chord and rest
                    voices = [[], [], [], []]
                    for e in m:
                        voices[int(e.findtext("track", "0")) % 4].append(e)
                bars.append([[e if e.tag == "Rest" else None for e in v if e.tag == "Rest" or (e.tag == "Chord" and not any(e.find(g) is not None for g in GRACE))]
                             for v in voices])
            mine.append(bars)
        parts.append(mine)
    return parts


def correct(mscx, tree):
    """Corrects the tree in place. Returns (rests moved, rests given their length, voices left alone or -1 for all)."""
    moved = timed = left = 0
    parts, root = score_voices(mscx), tree.getroot()
    xparts = root.findall("part")
    # The export can lack bars the score has; then no bar can be told from its neighbour.
    if len(parts) != len(xparts) or any(len(st) != len(xp.findall("measure")) for staves, xp in zip(parts, xparts) for st in staves):
        return 0, 0, -1
    for staves, xp in zip(parts, xparts):
        div = Fraction(1)
        for b, xm in enumerate(xp.findall("measure")):
            for d in xm.iter("divisions"):
                div = Fraction(d.text)
            voices = {}
            for n in xm.findall("note"):
                if n.find("chord") is None and n.find("grace") is None:
                    voices.setdefault(int(n.findtext("voice", "1")), []).append(n)
            lasts = {}      # the note's element -> its corrected length, in divisions
            for number, ns in voices.items():
                st, v = divmod(number - 1, 4)
                want = staves[st][b][v] if st < len(staves) and b < len(staves[st]) and v < len(staves[st][b]) else []
                if [w is not None for w in want] != [n.find("rest") is not None for n in ns]:
                    left += 1
                    continue
                for w, n in zip(want, ns):
                    if w is None:
                        continue
                    to = st + int(w.findtext("staffMove") or w.findtext("move") or 0)
                    if to != st and 0 <= to < len(staves) and n.find("staff") is not None and n.findtext("staff") == str(st + 1):
                        n.find("staff").text = str(to + 1)
                        moved += 1
                    if w.findtext("durationType") == "measure":
                        d = w.find("duration")      # "3/4", or z="3" n="4" in MuseScore 2
                        q = Fraction(d.text.strip() if d.text and d.text.strip() else d.get("z") + "/" + d.get("n")) * 4
                    else:
                        base = q = Fraction(VALUE.get(w.findtext("durationType"), 0))
                        for _ in range(int(w.findtext("dots", "0"))):
                            base /= 2
                            q += base
                        t = n.find("time-modification")
                        if t is not None:
                            q *= Fraction(int(t.findtext("normal-notes")), int(t.findtext("actual-notes")))
                    new = q * div
                    if new.denominator == 1 and new > 0 and int(n.findtext("duration")) != new:
                        lasts[n] = int(new)
                        timed += 1
            if not lasts:
                continue
            # The voices still start together: the way back is as long as what came before it.
            before = now = 0
            for e in xm:
                d = e.find("duration")
                if d is None or e.find("chord") is not None:
                    continue
                if e.tag == "backup":
                    before -= int(d.text)
                    d.text = str(now if before <= 0 else max(1, now - before))
                    now -= int(d.text)
                else:
                    before += int(d.text)
                    if e in lasts:
                        d.text = str(lasts[e])
                    now += int(d.text)
    return moved, timed, left


if __name__ == "__main__":
    tree = ET.parse(sys.argv[2])
    result = correct(sys.argv[1], tree)
    tree.write(sys.argv[3], encoding="UTF-8", xml_declaration=True)
    print("rests moved to the staff they are drawn on: %d; rests given their written length: %d; voices left alone: %d" % result)
