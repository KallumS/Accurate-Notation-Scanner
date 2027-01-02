#!/usr/bin/env python3
"""Checks the comparison itself (0024) on small bars worked out by hand.

    python3 Tests/test_compare.py      (needs music21 for the last class)
"""
import os, sys, tempfile, unittest
import xml.etree.ElementTree as ET
from collections import Counter
from fractions import Fraction
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import truth
from truth import correct, settle, spell, ties
try:
    import compare
except ImportError:
    compare = None


def part(*bars):
    return [Counter(b.split()) for b in bars]


@unittest.skipIf(compare is None, "music21 is not installed")
class LiningUp(unittest.TestCase):
    def test_the_same(self):
        p = [part("a b", "c", "d")]
        self.assertEqual(compare.line_up(p, p), [(0, 0), (1, 1), (2, 2)])

    def test_one_bar_not_read(self):
        self.assertEqual(compare.line_up([part("a b", "c d", "e f")], [part("a b", "e f")]), [(0, 0), (1, None), (2, 1)])

    def test_one_bar_too_many(self):
        self.assertEqual(compare.line_up([part("a b", "e f")], [part("a b", "c d", "e f")]), [(0, 0), (None, 1), (1, 2)])

    def test_music_that_repeats_keeps_its_place(self):
        # One note wrong in bar 2; bars 3 and 4 are the same music as bars 1 and 2.
        truth = [part("a b c", "d e f", "a b c", "d e f")]
        read = [part("a b c", "d e x", "a b c", "d e f")]
        self.assertEqual(compare.line_up(truth, read), [(0, 0), (1, 1), (2, 2), (3, 3)])

    def test_every_bar_a_little_wrong_is_still_bar_for_bar(self):
        truth = [part("a b c", "a b d", "a b c", "a b d")]
        read = [part("a b x", "a b x", "a b x", "a b x")]
        self.assertEqual(compare.line_up(truth, read), [(0, 0), (1, 1), (2, 2), (3, 3)])

    def test_the_parts_decide_together(self):
        # The upper part rests throughout; only the lower one tells which bar is missing.
        truth = [part("r", "r", "r"), part("a", "b", "c")]
        read = [part("r", "r"), part("a", "c")]
        self.assertEqual(compare.line_up(truth, read), [(0, 0), (1, None), (2, 1)])

    def test_a_part_that_was_not_read(self):
        self.assertEqual(compare.line_up([part("a", "b"), part("c", "d")], [part("a", "b")]), [(0, 0), (1, 1)])


PICKUP = """<score-partwise version="3.1"><part-list><score-part id="P1"><part-name>A</part-name></score-part></part-list>
<part id="P1"><measure number="0" implicit="yes"><attributes><divisions>2</divisions><time><beats>4</beats><beat-type>4</beat-type></time>
</attributes><note><rest measure="yes"/><duration>2</duration><voice>1</voice></note></measure></part></score-partwise>"""


@unittest.skipIf(compare is None, "music21 is not installed")
class Rests(unittest.TestCase):
    def test_a_whole_bar_rest_lasts_as_long_as_the_file_says(self):
        with tempfile.NamedTemporaryFile("w", suffix=".musicxml", delete=False) as f:
            f.write(PICKUP)
        try:
            bars = compare.events(f.name)[0]
        finally:
            os.unlink(f.name)
        self.assertEqual([(str(k[1]), float(k[2])) for k in bars[0]], [("rest", 1.0)])


def score(staves, bars):
    """bars: for each staff, the inside of its one <voice>"""
    return ("<museScore><Score><Part>" + "".join(f'<Staff id="{i + 1}"/>' for i in range(staves)) + "</Part>"
            + "".join(f'<Staff id="{i + 1}"><Measure><voice>{b}</voice></Measure></Staff>' for i, b in enumerate(bars)) + "</Score></museScore>")


def corrected(mscx, notes):
    xml = ('<score-partwise><part id="P1"><measure number="1"><attributes><divisions>6</divisions></attributes>' + notes + "</measure></part></score-partwise>")
    with tempfile.NamedTemporaryFile("w", suffix=".mscx", delete=False) as f:
        f.write(mscx)
    tree = ET.ElementTree(ET.fromstring(xml))
    try:
        result = correct(f.name, tree)
    finally:
        os.unlink(f.name)
    return result, [(e.tag, e.findtext("staff"), e.findtext("duration")) for e in tree.getroot().find("part/measure") if e.tag != "attributes"]


def settled(mscx, divisions, notes):
    tree = ET.ElementTree(ET.fromstring(f'<score-partwise><part id="P1"><measure number="1"><attributes><divisions>{divisions}</divisions></attributes>'
                                        + notes + "</measure></part></score-partwise>"))
    with tempfile.NamedTemporaryFile("w", suffix=".mscx", delete=False) as f:
        f.write(mscx)
    try:
        result = settle(f.name, tree)
    finally:
        os.unlink(f.name)
    return result, [(e.tag, e.findtext("staff"), e.findtext("duration")) for e in tree.getroot().find("part/measure") if e.tag not in ("attributes", "backup")
                    or (e.tag == "backup" and divisions == 6)]


NEXT = "</voice><voice>"
REST = "<Rest>{}<durationType>quarter</durationType></Rest>"
CHORD = "<Chord><durationType>quarter</durationType><Note><pitch>60</pitch></Note></Chord>"


def xnote(voice, staff, duration, rest=False):
    return (f"<note>{'<rest/>' if rest else '<pitch><step>C</step><octave>4</octave></pitch>'}<duration>{duration}</duration>"
            f"<voice>{voice}</voice><type>quarter</type><staff>{staff}</staff></note>")


class Truth(unittest.TestCase):
    def test_a_rest_goes_to_the_staff_it_is_drawn_on(self):
        mscx = score(2, [REST.format("<staffMove>1</staffMove>") + CHORD, CHORD + CHORD])
        result, notes = corrected(mscx, xnote(1, 1, 6, True) + xnote(1, 1, 6) + "<backup><duration>12</duration></backup>" + xnote(5, 2, 6) + xnote(5, 2, 6))
        self.assertEqual(result, (1, 0, 0))
        self.assertEqual([n[1] for n in notes], ["2", "1", None, "2", "2"])

    def test_a_rest_gets_its_written_length_and_the_next_voice_still_starts_together(self):
        # A quarter rest exported as 4 of 6 divisions; then the way back is 12, not 10.
        mscx = score(2, [REST.format("") + CHORD, CHORD + CHORD])
        result, notes = corrected(mscx, xnote(1, 1, 4, True) + xnote(1, 1, 6) + "<backup><duration>10</duration></backup>" + xnote(5, 2, 6) + xnote(5, 2, 6))
        self.assertEqual(result, (0, 1, 0))
        self.assertEqual([n[2] for n in notes], ["6", "6", "12", "6", "6"])

    def test_a_voice_that_does_not_agree_is_left_alone(self):
        mscx = score(1, [REST.format("<staffMove>1</staffMove>")])
        result, notes = corrected(mscx, xnote(1, 1, 6) + xnote(1, 1, 6))
        self.assertEqual(result, (0, 0, 1))
        self.assertEqual([n[1] for n in notes], ["1", "1"])

    def test_a_piece_with_other_bars_is_left_alone(self):
        mscx = score(1, [REST.format("")]).replace("</Measure>", "</Measure><Measure><voice></voice></Measure>")
        result, notes = corrected(mscx, xnote(1, 1, 4, True))
        self.assertEqual(result, (0, 0, -1))
        self.assertEqual(notes, [("note", "1", "4")])

    def test_seven_in_the_time_of_four_are_exact_sevenths(self):
        # Seven 16ths in a quarter of 480 units are 68.57 each; the file says 69, and the way back 480.
        mscx = score(1, [CHORD * 7 + NEXT + CHORD])
        seven = ("<note><pitch><step>C</step><octave>4</octave></pitch><duration>69</duration><voice>1</voice><type>16th</type>"
                 "<time-modification><actual-notes>7</actual-notes><normal-notes>4</normal-notes></time-modification><staff>1</staff></note>")
        result, notes = settled(mscx, 480, seven * 7 + "<backup><duration>480</duration></backup>" + xnote(2, 1, 480))
        self.assertEqual(result, (7, 1))        # the second voice began 3 units late
        unit = Fraction(1, 3360)                # 480 and sevenths together
        self.assertEqual([int(n[2]) * unit for n in notes], [Fraction(1, 7)] * 7 + [1])

    def test_a_voice_begins_where_the_score_begins_it(self):
        # Two quarters, and a way back of only one: the second voice would start on the second beat.
        mscx = score(1, [CHORD + CHORD + NEXT + CHORD + CHORD])
        result, notes = settled(mscx, 6, xnote(1, 1, 6) + xnote(1, 1, 6) + "<backup><duration>6</duration></backup>" + xnote(2, 1, 6) + xnote(2, 1, 6))
        self.assertEqual(result, (0, 1))
        self.assertEqual([n[2] for n in notes], ["6", "6", "12", "6", "6"])

    def test_a_voice_that_starts_late_in_the_score_starts_late(self):
        late = "<location><fractions>1/4</fractions></location>" + CHORD
        mscx = score(1, [CHORD + CHORD + NEXT + late])
        result, notes = settled(mscx, 6, xnote(1, 1, 6) + xnote(1, 1, 6) + "<backup><duration>6</duration></backup>" + xnote(2, 1, 6))
        self.assertEqual(result, (0, 0))
        self.assertEqual([n[2] for n in notes], ["6", "6", "6", "6"])

    def spelled(self, chords, notes, extra=""):
        """chords: (pitch, tpc) as MuseScore writes them; notes: (step, alter or None, octave) as exported"""
        mscx = score(1, ["".join(f"<Chord><durationType>quarter</durationType><Note><pitch>{p}</pitch><tpc>{t}</tpc></Note></Chord>" for p, t in chords)])
        xml = "".join(f"<note><pitch><step>{s}</step>" + (f"<alter>{a}</alter>" if a is not None else "") + f"<octave>{o}</octave></pitch><duration>1</duration><voice>1</voice></note>" for s, a, o in notes)
        tree = ET.ElementTree(ET.fromstring(f'<score-partwise><part id="P1"><measure number="1"><attributes>{extra}</attributes>{xml}</measure></part></score-partwise>'))
        with tempfile.NamedTemporaryFile("w", suffix=".mscx", delete=False) as f:
            f.write(mscx)
        try:
            n = spell(f.name, tree)
        finally:
            os.unlink(f.name)
        return n, [(p.findtext("step"), p.findtext("alter"), p.findtext("octave")) for p in tree.getroot().iter("pitch")]

    @unittest.skipIf(compare is None, "music21 is not installed")
    def test_a_natural_and_a_sharp_in_one_sign_is_a_sharp(self):
        xml = "".join(f"<note><pitch><step>F</step><alter>{a}</alter><octave>5</octave></pitch><duration>1</duration><type>quarter</type><accidental>{sign}</accidental></note>"
                      for a, sign in ((2, "double-sharp"), (1, "natural-sharp"), (-1, "natural-flat")))
        with tempfile.NamedTemporaryFile("w", suffix=".musicxml", delete=False) as f:
            f.write('<score-partwise><part-list><score-part id="P1"><part-name>A</part-name></score-part></part-list><part id="P1"><measure number="1"><attributes><divisions>1</divisions></attributes>' + xml + "</measure></part></score-partwise>")
        try:
            self.assertEqual(sorted((o, p) for o, p, _, _ in compare.events(f.name)[0][0]), [(0, "F##5"), (1, "F#5"), (2, "F-5")])
        finally:
            os.unlink(f.name)

    @unittest.skipIf(compare is None, "music21 is not installed")
    def test_a_hidden_note_that_shares_a_printed_head_stays(self):
        # Two voices on C4, one head and two stems: the file hides one of the two. The other hidden notes have nothing
        # printed at their place (D4), or no stem either (the third voice, a turn written out for playing).
        def n(step, duration, voice, hidden="", stem="up"):
            return f"<note{hidden}><pitch><step>{step}</step><octave>4</octave></pitch><duration>{duration}</duration><voice>{voice}</voice><type>quarter</type><stem>{stem}</stem></note>"
        no, back = ' print-object="no"', "<backup><duration>2</duration></backup>"
        xml = n("C", 2, 1) + back + n("C", 1, 2, no, "down") + n("D", 1, 2, no, "down") + back + n("C", 1, 3, no, "none") + n("E", 1, 3, no, "none")
        with tempfile.NamedTemporaryFile("w", suffix=".musicxml", delete=False) as f:
            f.write('<score-partwise><part-list><score-part id="P1"><part-name>A</part-name></score-part></part-list><part id="P1"><measure number="1"><attributes><divisions>1</divisions></attributes>' + xml + "</measure></part></score-partwise>")
        try:
            self.assertEqual(sorted(compare.events(f.name)[0][0].elements()), [(0, "C4", 1, ""), (0, "C4", 2, "")])
        finally:
            os.unlink(f.name)

    @unittest.skipIf(compare is None, "music21 is not installed")
    def test_notes_that_are_not_printed_are_left_out(self):
        def n(step, chord="", hidden=""):
            return f"<note{hidden}>{chord}<pitch><step>{step}</step><octave>4</octave></pitch><duration>1</duration><type>quarter</type></note>"
        no, ch = ' print-object="no"', "<chord/>"
        xml = n("C", hidden=no) + n("D") + n("E", ch, no) + n("F", hidden=no) + n("G", ch) + n("A", hidden=no) + n("B", ch, no)
        with tempfile.NamedTemporaryFile("w", suffix=".musicxml", delete=False) as f:
            f.write('<score-partwise><part-list><score-part id="P1"><part-name>A</part-name></score-part></part-list><part id="P1"><measure number="1"><attributes><divisions>1</divisions></attributes>' + xml + "</measure></part></score-partwise>")
        try:
            self.assertEqual(sorted((o, p) for o, p, _, _ in compare.events(f.name)[0][0]), [(1, "D4"), (2, "G4")])
        finally:
            os.unlink(f.name)

    # MuseScore's tpc counts fifths: F 13, C 14 ... B 19, F sharp 20, B flat 12, C flat 7.
    def test_a_sharp_the_export_lost_is_given_back(self):
        self.assertEqual(self.spelled([(66, 20), (70, 12), (59, 7), (60, 14)], [("F", None, 4), ("B", None, 4), ("C", None, 4), ("C", None, 4)]),
                         (3, [("F", "1", "4"), ("B", "-1", "4"), ("C", "-1", "4"), ("C", None, "4")]))

    def test_other_letters_or_a_transposing_part_are_left_alone(self):
        self.assertEqual(self.spelled([(66, 20)], [("G", None, 4)])[0], 0)
        self.assertEqual(self.spelled([(66, 20)], [("F", None, 4)], "<transpose><chromatic>-2</chromatic></transpose>")[0], 0)


LENGTH = {1: "quarter", 2: "half"}


def tied(voices, hide=()):
    """voices: lists of (length, tie ends), all on middle C. hide: {(voice, note): inside of its <Tie>}. Returns (result, tie ends per voice)."""
    inside, xml = [], ""
    for v, notes in enumerate(voices):
        chords = ""
        for k, (q, _) in enumerate(notes):
            spanner = f'<Spanner type="Tie"><Tie>{dict(hide)[v, k]}</Tie></Spanner>' if (v, k) in dict(hide) else ""
            chords += f"<Chord><durationType>{LENGTH[q]}</durationType><Note>{spanner}<pitch>60</pitch></Note></Chord>"
        inside.append(chords)
        if v:
            xml += f"<backup><duration>{sum(q for q, _ in voices[v - 1])}</duration></backup>"
        for q, ends in notes:
            xml += (f"<note><pitch><step>C</step><octave>4</octave></pitch><duration>{q}</duration>" + "".join(f'<tie type="{e}"/>' for e in ends)
                    + f"<voice>{v + 1}</voice><notations>" + "".join(f'<tied type="{e}"/>' for e in ends) + "</notations></note>")
    tree = ET.ElementTree(ET.fromstring('<score-partwise><part id="P1"><measure number="1"><attributes><divisions>1</divisions></attributes>' + xml + "</measure></part></score-partwise>"))
    with tempfile.NamedTemporaryFile("w", suffix=".mscx", delete=False) as f:
        f.write(score(1, [NEXT.join(inside)]))
    try:
        result = ties(f.name, tree)
    finally:
        os.unlink(f.name)
    out = {}
    for n in tree.getroot().iter("note"):
        ends = [t.get("type") for t in n.findall("tie")]
        assert ends == [t.get("type") for t in n.findall("notations/tied")]
        out.setdefault(n.findtext("voice"), []).append(ends)
    return result, list(out.values())


class Ties(unittest.TestCase):
    HIDDEN = "<TieSegment><visible>0</visible></TieSegment>"

    def test_a_tie_hidden_in_the_score_is_taken_out_at_both_ends(self):
        self.assertEqual(tied([[(2, ["start"]), (2, ["stop"])]], {(0, 0): "<visible>0</visible>" + self.HIDDEN}), ((1, 0), [[[], []]]))

    def test_a_tie_is_drawn_unless_each_piece_of_it_is_hidden(self):
        # MuseScore prints these: String Quartet op. 59 no. 3, first bar, has the first kind.
        for inside in ("<visible>0</visible>", "<TieSegment/>", self.HIDDEN + "<TieSegment/>"):
            self.assertEqual(tied([[(2, ["start"]), (2, ["stop"])]], {(0, 0): inside}), ((0, 0), [[["start"], ["stop"]]]))

    def test_a_tie_goes_to_the_voice_whose_note_reaches_its_other_end(self):
        # Two voices on one head: a quarter that carries the tie, and the half that lasts until the tied note.
        self.assertEqual(tied([[(1, ["start"])], [(2, []), (2, ["stop"])]]), ((0, 1), [[[]], [["start"], ["stop"]]]))

    def test_a_tie_that_reaches_a_note_stays(self):
        self.assertEqual(tied([[(2, ["start"]), (2, ["stop"])], [(2, []), (2, [])]]), ((0, 0), [[["start"], ["stop"]], [[], []]]))

    def test_a_tie_that_no_voice_brings_to_an_end_stays(self):
        self.assertEqual(tied([[(1, ["start"])], [(2, []), (2, [])]]), ((0, 0), [[["start"]], [[], []]]))



def as_printed(staves, sizes=None):
    """One part, its staves one after the other in each bar. staves: for each, its time signature's inside and its bars, each a
    list of (hidden ratio or None, written lengths). Returns the count changed and the lengths each bar then has."""
    unit, base = 48, {2: "half", 1: "quarter", 0.5: "eighth"}
    mscx, bars = "", [""] * len(staves[0][1])
    for st, (sig, content) in enumerate(staves, 1):
        mscx += f'<Staff id="{st}">'
        for b, (ratio, lengths) in enumerate(content):
            inside = "".join(f"<Chord><durationType>{base[d]}</durationType></Chord>" for d in lengths)
            if ratio:
                n, d, visible = ratio
                inside = f"<Tuplet>{'' if visible else '<visible>0</visible>'}<normalNotes>{d}</normalNotes><actualNotes>{n}</actualNotes></Tuplet>{inside}<endTuplet/>"
            mscx += "<Measure><voice>" + (f"<TimeSig>{sig}</TimeSig>" if b == 0 else "") + inside + "</voice></Measure>"
            scale = ratio[1] / ratio[0] if ratio else 1
            sounding = [round(d * scale * unit) for d in lengths]
            back = f"<backup><duration>{bar_total}</duration></backup>" if st > 1 and (bar_total := sum(round(x * (staves[st - 2][1][b][0][1] / staves[st - 2][1][b][0][0] if staves[st - 2][1][b][0] else 1) * unit) for x in staves[st - 2][1][b][1])) else ""
            bars[b] += back + "".join(f"<note><duration>{x}</duration><voice>{st}</voice><staff>{st}</staff></note>" for x in sounding)
        mscx += "</Staff>"
    mscx = "<museScore><Score><Part>" + "".join(f'<Staff id="{k}"/>' for k in range(1, len(staves) + 1)) + "</Part>" + mscx + "</Score></museScore>"
    tree = ET.ElementTree(ET.fromstring("<score-partwise><part>" + "".join(
        "<measure>" + (f"<attributes><divisions>{unit}</divisions></attributes>" if b == 0 else "") + x + "</measure>" for b, x in enumerate(bars)) + "</part></score-partwise>"))
    with tempfile.NamedTemporaryFile("w", suffix=".mscx") as f:
        f.write(mscx)
        f.flush()
        n = truth.as_printed(f.name, tree)
    return n, [[int(x.findtext("duration")) / unit for x in m.findall("note")] for m in tree.iter("measure")]


# A staff that prints one time signature while the score counts another (0039).
class Printed(unittest.TestCase):
    TWO = "<sigN>6</sigN><sigD>8</sigD><textN>2</textN><textD>4</textD>"     # prints 2/4, counts 6/8

    def test_hidden_duplets_under_a_printed_time_last_as_printed(self):
        self.assertEqual(as_printed([(self.TWO, [((2, 3, 0), [1, 1]), ((2, 3, 0), [1, 0.5, 0.5])])]), (2, [[1, 1], [1, 0.5, 0.5]]))

    def test_a_staff_beside_it_in_its_own_time_is_left_alone(self):
        self.assertEqual(as_printed([(self.TWO, [((2, 3, 0), [1, 1])]), ("<sigN>6</sigN><sigD>8</sigD>", [(None, [1, 0.5, 1, 0.5])])]), (1, [[1, 1, 1, 0.5, 1, 0.5]]))

    def test_a_number_that_is_printed_says_the_page_does_not_mean_it(self):
        self.assertEqual(as_printed([(self.TWO, [((2, 3, 1), [1, 1])])]), (0, [[1.5, 1.5]]))

    def test_one_bar_that_does_not_fit_leaves_all_under_that_signature_alone(self):
        self.assertEqual(as_printed([(self.TWO, [((2, 3, 0), [1, 1]), (None, [2, 1])])]), (0, [[1.5, 1.5], [2, 1]]))


if __name__ == "__main__":
    unittest.main()
