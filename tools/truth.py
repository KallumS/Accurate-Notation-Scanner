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

And for the time everything stands at (0033):

- Lengths are whole numbers of a small unit, so seven notes in the time of four come out
  a little too short or too long. The note itself (its value, dots and tuplet) says it exactly.
- Where a staff counts in a time of its own, the way back to the start of the bar is
  reckoned wrongly, and its other voices start late. The score says where each one starts.

And for sharps and flats (0036):

- In a few scores the export loses the sharps and flats of a whole part: a note printed with a sharp
  has one for show (<accidental>) and none that sounds (<alter>). The score has them.

And for ties (0038):

- A tie can be hidden in the score, each piece of it; the page does not print it, and the export has it all the same.
- Where two voices share a head, the tie can hang on the one whose note is over before the other end
  begins. It reaches nothing there. The other voice's note lasts until the tied one: the tie is that one's.

And for a time signature that prints one thing and counts another (0039):

- A staff can print 2/4 where the score counts 6/8, its notes in tuplets that are hidden. The page then shows
  a bar of 2/4, and the lengths are given as printed. Only where the notes as written fill the printed time.

Only the score file is used, never what the reader read. A voice whose notes and
rests do not agree one by one between the two files is left as it is, and counted;
so is a whole piece (-1) whose parts or bars are not the same in number.
"""
import math
import sys
import zipfile
import xml.etree.ElementTree as ET
from fractions import Fraction

VALUE = {"breve": 8, "whole": 4, "half": 2, "quarter": 1}
VALUE.update({n: Fraction(1, 2 ** (k + 1)) for k, n in enumerate(("eighth", "16th", "32nd", "64th", "128th", "256th"))})
GRACE = ("acciaccatura", "appoggiatura", "grace4", "grace8after", "grace16", "grace16after", "grace32", "grace32after")


def start_of(voice):
    """Where in its bar a voice's first chord or rest stands, in quarters"""
    at = Fraction(0)
    for e in voice:
        if e.tag in ("Chord", "Rest"):
            break
        if e.tag == "location" and e.find("fractions") is not None:
            at += Fraction(e.findtext("fractions")) * 4
    return at


def score_voices(mscx, starts=None):
    """[part][staff in part][bar][voice] -> its chords and rests in order: None for a chord, or a rest's element.
    starts, if given, gets (part, staff in part, bar, voice) -> where the voice begins; not for MuseScore 2's files."""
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
                if starts is not None:
                    for v, voice in enumerate(voices):
                        starts[len(parts), len(mine), len(bars), v] = start_of(voice)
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


def written(n):
    """The length a note says it has: its value, dots and tuplet, in quarters; None if it says none"""
    value = VALUE.get(n.findtext("type"))
    if value is None or n.find("grace") is not None:
        return None
    q = Fraction(value) * (2 - Fraction(1, 2 ** len(n.findall("dot"))))
    t = n.find("time-modification")
    return q if t is None else q * Fraction(int(t.findtext("normal-notes")), int(t.findtext("actual-notes")))


def settle(mscx, tree):
    """Rounded lengths made exact, and voices begun where the score begins them; in place, after correct().
    Returns (notes made exact, voices begun elsewhere)."""
    starts = {}
    parts, xparts = score_voices(mscx, starts), tree.getroot().findall("part")
    same = len(parts) == len(xparts) and all(len(st) == len(xp.findall("measure")) for staves, xp in zip(parts, xparts) for st in staves)
    exact = moved = 0
    for p, xp in enumerate(xparts):
        div, new, units = Fraction(1), {}, {1}
        for xm in xp.findall("measure"):
            for e in xm:
                if e.tag == "attributes" and e.find("divisions") is not None:
                    div = Fraction(e.findtext("divisions"))
                    units.add(int(div))
                elif e.tag == "note":
                    q = written(e)
                    if q is not None and 0 < abs(Fraction(e.findtext("duration")) / div - q) <= 1 / div:
                        new[e] = q
                        units.add(q.denominator)
                        exact += 1
        unit = math.lcm(*units)
        div = Fraction(1)
        for b, xm in enumerate(xp.findall("measure")):
            was = now = Fraction(0)     # where the file is, and where it should be
            seen, here = set(), list(xm)
            for k, e in enumerate(here):
                if e.tag == "attributes" and e.find("divisions") is not None:
                    div = Fraction(e.findtext("divisions"))
                    e.find("divisions").text = str(unit)
                d = e.find("duration")
                if d is None:
                    continue
                q = Fraction(d.text) / div
                if e.tag == "backup":
                    was -= q
                    to, gap, voice = was, Fraction(0), None
                    for f in here[k + 1:]:
                        if f.tag == "backup":
                            break
                        if f.tag == "forward":
                            gap += Fraction(f.findtext("duration")) / div
                        if f.tag == "note":
                            voice = int(f.findtext("voice", "1"))
                            break
                    if voice is not None and voice not in seen and same:
                        st, v = divmod(voice - 1, 4)
                        at = starts.get((p, st, b, v))
                        if at is not None and at - gap >= 0 and at - gap != to:
                            to = at - gap
                            moved += 1
                    q, now = now - to, to
                    if q <= 0:          # it is there already, or the way is forward
                        if q == 0:
                            xm.remove(e)
                            continue
                        e.tag, q = "forward", -q
                else:
                    q0, q = q, new.get(e, q)
                    if e.find("chord") is None:
                        was += q0
                        now += q
                    if e.tag == "note":
                        seen.add(int(e.findtext("voice", "1")))
                d.text = str(int(q * unit))
    return exact, moved


def spell(mscx, tree):
    """Sharps and flats the export leaves out, or adds, given back from the score; in place. Returns the notes changed.

    Only where a voice has the same letters in the same octaves, chord by chord, in both files."""
    if mscx.endswith(".mscz"):
        with zipfile.ZipFile(mscx) as z:
            score = ET.fromstring(z.read(next(n for n in z.namelist() if n.endswith(".mscx"))))
    else:
        score = ET.parse(mscx).getroot()
    score = score.find("Score") if score.find("Score") is not None else score
    staves = {s.get("id"): s.findall("Measure") for s in score.findall("Staff")}
    parts, xparts = score.findall("Part"), tree.getroot().findall("part")
    if len(parts) != len(xparts):
        return 0
    changed = 0
    for part, xp in zip(parts, xparts):
        mine, bars = [staves[s.get("id")] for s in part.findall("Staff")], xp.findall("measure")
        if xp.find(".//transpose") is not None or any(len(m) != len(bars) for m in mine):
            continue
        for b, xm in enumerate(bars):
            voices = {}
            for n in xm.findall("note"):
                if n.find("pitch") is not None:
                    chords = voices.setdefault(int(n.findtext("voice", "1")), [])
                    if n.find("chord") is None or not chords:
                        chords.append([])
                    chords[-1].append(n)
            for number, chords in voices.items():
                st, v = divmod(number - 1, 4)
                there = mine[st][b].findall("voice") if st < len(mine) else []
                want = []
                for c in (there[v].iter("Chord") if v < len(there) else ()):
                    want.append([])
                    for n in c.findall("Note"):
                        pitch, line = int(n.findtext("pitch")), int(n.findtext("tpc")) - 13      # fifths up from F
                        alter = line // 7
                        want[-1].append(((pitch - alter) // 12 - 1, "FCGDAEB"[line % 7], alter))
                have = [[(int(n.findtext("pitch/octave")), n.findtext("pitch/step"), int(float(n.findtext("pitch/alter", "0")))) for n in c] for c in chords]
                if [sorted(x[:2] for x in c) for c in want] != [sorted(x[:2] for x in c) for c in have]:
                    continue
                for c, w, h in zip(chords, want, have):
                    for n, was in zip(c, h):
                        if was in w:
                            w.remove(was)       # as the score has it
                    for n, was in zip(c, h):
                        new = next((x for x in w if x[:2] == was[:2]), None)
                        if new is None or sum(x[:2] == was[:2] for x in h) > 1:
                            continue
                        w.remove(new)
                        p, a = n.find("pitch"), n.find("pitch/alter")
                        if a is None:
                            a = ET.Element("alter")
                            p.insert(1, a)
                        a.text = str(new[2])
                        changed += 1
    return changed


def score_chords(measure):
    """[voice] -> its chords in order, grace notes too; MuseScore 2 writes the voice, as a track, on each chord"""
    voices = measure.findall("voice")
    if voices:
        return [list(v.iter("Chord")) for v in voices]
    out = [[], [], [], []]
    for c in measure.findall("Chord"):
        out[int(c.findtext("track", "0")) % 4].append(c)
    return out


def untie(n, end):
    for parent, tag in ((n, "tie"), (n.find("notations"), "tied")):
        for t in (parent.findall(tag) if parent is not None else ()):
            if t.get("type") == end:
                parent.remove(t)


def ties(mscx, tree):
    """Takes out ties the score hides, and hangs a tie on the voice whose note lasts until its other end;
    in place, after settle(). Returns (ties taken out, ties moved)."""
    if mscx.endswith(".mscz"):
        with zipfile.ZipFile(mscx) as z:
            score = ET.fromstring(z.read(next(n for n in z.namelist() if n.endswith(".mscx"))))
    else:
        score = ET.parse(mscx).getroot()
    score = score.find("Score") if score.find("Score") is not None else score
    staves = {s.get("id"): s.findall("Measure") for s in score.findall("Staff")}
    parts, xparts = score.findall("Part"), tree.getroot().findall("part")
    hidden = moved = 0
    for p, xp in enumerate(xparts):
        bars = xp.findall("measure")
        mine = [staves[s.get("id")] for s in parts[p].findall("Staff")] if len(parts) == len(xparts) else []
        agree = bool(mine) and all(len(m) == len(bars) for m in mine)
        start, div, places, unseen = Fraction(0), Fraction(1), {}, []
        everything = []
        for b, xm in enumerate(bars):
            at = last = most = Fraction(0)
            voices = {}
            for e in xm:
                if e.tag == "attributes" and e.find("divisions") is not None:
                    div = Fraction(e.findtext("divisions"))
                d = Fraction(e.findtext("duration", "0")) / div if e.tag in ("note", "backup", "forward") else 0
                if e.tag == "backup":
                    at -= d
                elif e.tag == "forward":
                    at += d
                elif e.tag == "note":
                    if e.find("chord") is None:
                        last, at = at, at + d
                    if e.find("pitch") is not None:
                        q = e.find("pitch")
                        sound = 12 * int(q.findtext("octave")) + {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[q.findtext("step")] + int(float(q.findtext("alter", "0")))
                        voice = int(e.findtext("voice", "1"))
                        x = {"note": e, "at": start + last, "end": start + last + d, "sound": sound, "voice": voice, "staff": e.findtext("staff", "1"), "grace": e.find("grace") is not None}
                        everything.append(x)
                        places.setdefault((x["at"], sound), []).append(x)
                        chords = voices.setdefault(voice, [])
                        if e.find("chord") is None or not chords:
                            chords.append([])
                        chords[-1].append(x)
                most = max(most, at)
            start += most
            for number, chords in voices.items():
                st, v = divmod(number - 1, 4)
                there = score_chords(mine[st][b]) if agree and st < len(mine) else []
                want = there[v] if v < len(there) else []
                if [len(c) for c in chords] != [len(w.findall("Note")) for w in want]:
                    continue
                pairs = [(sorted(c, key=lambda x: x["sound"]), sorted(w.findall("Note"), key=lambda n: int(n.findtext("pitch")))) for c, w in zip(chords, want)]
                # The export may be written for a transposing instrument: the same distance throughout.
                if len({x["sound"] + 12 - int(n.findtext("pitch")) for c, w in pairs for x, n in zip(c, w)}) != 1:
                    continue
                for c, w in pairs:
                    for x, n in zip(c, w):
                        t = n.find("Spanner[@type='Tie']/Tie") if n.find("Tie") is None else n.find("Tie")
                        # MuseScore draws a tie in pieces, and hides those marked so; the mark on the tie alone hides nothing.
                        pieces = t.findall("TieSegment") if t is not None else []
                        if pieces and all(x.findtext("visible") == "0" for x in pieces):
                            unseen.append(x)

        def has(x, end):
            return any(t.get("type") == end for t in x["note"].findall("tie"))

        def lands(x):
            return [y for y in places.get((x["end"], x["sound"]), []) if y is not x and has(y, "stop")]

        for x in unseen:
            if has(x, "start"):
                to = sorted(lands(x), key=lambda y: (y["voice"] != x["voice"], y["grace"]))
                untie(x["note"], "start")
                if to:
                    untie(to[0]["note"], "stop")
                hidden += 1
        for x in everything:
            if x["grace"] or not has(x, "start") or places.get((x["end"], x["sound"])):
                continue
            for z in places[x["at"], x["sound"]]:
                if z["voice"] != x["voice"] and z["staff"] == x["staff"] and not z["grace"] and not has(z, "start") and lands(z):
                    for parent, tag in ((x["note"], "tie"), (x["note"].find("notations"), "tied")):
                        t = next((t for t in (parent.findall(tag) if parent is not None else ()) if t.get("type") == "start"), None)
                        if t is None:
                            continue
                        parent.remove(t)
                        home = z["note"]
                        if tag == "tied":
                            home = home.find("notations") if home.find("notations") is not None else ET.SubElement(home, "notations")
                            home.append(t)
                        else:       # after the duration, as MusicXML has it
                            home.insert(list(home).index(home.find("duration")) + 1, t)
                    moved += 1
                    break
    return hidden, moved


def as_printed(mscx, tree):
    """Bars whose staff prints another time than the score counts, their tuplets hidden, get the lengths the page
    shows; in place, after settle(). Returns the staves' bars changed."""
    if mscx.endswith(".mscz"):
        with zipfile.ZipFile(mscx) as z:
            score = ET.fromstring(z.read(next(n for n in z.namelist() if n.endswith(".mscx"))))
    else:
        score = ET.parse(mscx).getroot()
    score = score.find("Score") if score.find("Score") is not None else score
    staves = {s.get("id"): s.findall("Measure") for s in score.findall("Staff")}
    parts, xparts = score.findall("Part"), tree.getroot().findall("part")
    if len(parts) != len(xparts):
        return 0
    changed = 0
    for part, xp in zip(parts, xparts):
        mine, bars = [staves[s.get("id")] for s in part.findall("Staff")], xp.findall("measure")
        if any(len(m) != len(bars) for m in mine):
            continue
        factors = [{} for _ in bars]        # bar -> staff -> what its lengths are multiplied by
        for st, measures in enumerate(mine, 1):
            counted = printed = None
            run, sound = [], True           # the bars under one time signature, and whether the page's time holds in all
            def close():
                for at, f in run if sound else ():
                    factors[at][st] = f
            for b, m in enumerate(measures):
                for t in m.iter("TimeSig"):
                    n, d = (t.findtext(k) for k in ("sigN", "sigD"))
                    if n is None:
                        continue
                    close()
                    run, sound = [], True
                    counted = Fraction(int(n) * 4, int(d))
                    tn, td = t.findtext("textN") or "", t.findtext("textD") or ""
                    if tn.isdigit() and td.isdigit():
                        printed = Fraction(int(tn) * 4, int(td))
                    elif t.findtext("visible") != "0" or printed is None:
                        printed = counted
                if printed in (None, counted) or m.get("len"):
                    continue
                factor, whole = printed / counted, True
                for v in m.findall("voice"):
                    inside = None           # the ratio of the outermost tuplet, if that is hidden
                    depth = 0
                    for e in v:
                        if e.tag == "Tuplet":
                            if depth == 0:
                                inside = Fraction(int(e.findtext("actualNotes")), int(e.findtext("normalNotes"))) if e.findtext("visible") == "0" else None
                            depth += 1
                        elif e.tag == "endTuplet":
                            depth -= 1
                        elif e.tag == "Rest" and e.findtext("durationType") == "measure":
                            pass
                        elif e.tag in ("Chord", "Rest") and not any(e.find(g) is not None for g in GRACE) and (depth == 0 or inside != factor):
                            whole = False
                if whole:
                    run.append((b, factor))
                sound = sound and whole
            close()
        div = Fraction(1)
        for b, xm in enumerate(bars):
            for d in xm.iter("divisions"):
                div = Fraction(d.text)
            if not factors[b]:
                continue
            at = last = Fraction(0)
            places = []                     # each note, where it begins and how long it lasts, as the page has it
            for e in xm:
                d = Fraction(e.findtext("duration", "0")) if e.tag in ("note", "backup", "forward") else 0
                if e.tag == "backup":
                    at -= d
                elif e.tag == "forward":
                    at += d
                elif e.tag == "note":
                    if e.find("chord") is None:
                        last, at = at, at + d
                    f = factors[b].get(int(e.findtext("staff", "1")), 1)
                    places.append((e, last * f, d * f))
            if any(x.denominator != 1 for _, *xs in places for x in xs):
                continue
            for e in list(xm):
                if e.tag in ("backup", "forward"):
                    xm.remove(e)
            at = Fraction(0)
            for e, start, lasts in places:
                if e.find("chord") is None:
                    if start != at:
                        move = ET.Element("backup" if start < at else "forward")
                        ET.SubElement(move, "duration").text = str(int(abs(start - at)))
                        xm.insert(list(xm).index(e), move)
                    at = start + lasts
                if e.find("duration") is not None:
                    e.find("duration").text = str(int(lasts))
            changed += len(factors[b])
    return changed


if __name__ == "__main__":
    tree = ET.parse(sys.argv[2])
    result = correct(sys.argv[1], tree)
    times = settle(sys.argv[1], tree)
    spelled = spell(sys.argv[1], tree)
    tied = ties(sys.argv[1], tree)
    printed = as_printed(sys.argv[1], tree)
    tree.write(sys.argv[3], encoding="UTF-8", xml_declaration=True)
    print("rests moved to the staff they are drawn on: %d; rests given their written length: %d; voices left alone: %d" % result
          + "; lengths made exact: %d; voices begun where the score begins them: %d" % times + "; sharps and flats as in the score: %d" % spelled + "; hidden ties taken out: %d; ties hung on the voice that reaches: %d" % tied
          + "; bars given the lengths their printed time has: %d" % printed)
