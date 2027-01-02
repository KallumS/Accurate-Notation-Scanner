"""Small MuseScore scores for page layouts and ordinary things the reader once got wrong.

    python3 tools/layoutscore.py outdir     # then: mscore3 -o x.pdf x.mscx, mscore3 -o x.musicxml x.mscx

ms_or_staff      an "or..." staff over one bar, a barline dotted inside a bar, two systems side by side
ms_rolled        so many rolled chords that their wavy lines, set sideways, outnumber the other signs
ms_loose_voice   a voice over a piano with no line joining them at the left
ms_long_rest     a rest of several bars, drawn as a thick line
ms_held_verses   five verses held under long notes: five lines, evenly spaced, that are not a staff
ms_small_staff   an easier line on a small staff under the voice; more grace notes than notes; a
                 natural over a note pushed to the left of its chord, which is not a change of key
ms_key_or_note   accidentals beside a key signature that are not part of it: a flat after three flats,
                 naturals of a cancelled key level with the first chord, two voices on one beat
ms_voice_divides one staff that becomes two, braced, and one again
ms_ties_voices   ties and slurs between equal notes, dotted ones too; a head two voices share, tied in
                 one; a voice that starts in the middle of a bar; another verse in small notes; a whole
                 note against another voice's stem; a triplet in one voice of two; signs high above
ms_hidden_time   the time changes while a voice's staff is hidden
ms_moved_curves  ties moved away from their notes and slurs moved in to where a tie would end, as people
                 do by hand, also over the end of a line: only how high they arch tells them apart
ms_either_curve  a tie moved to where a slur stands (bar 1), slurs moved to where a tie stands (2 and 3):
                 the page does not say which, so each must be marked; bar 4 is plain
ms_rests         a pickup in which the voice rests and another voice is hidden, and the short last bar
                 that completes it; rests of the piano's upper staff that hang nearer to the lower one
                 (bar 2) and the reverse (bar 3); a rest under a triplet of the other voice (bar 4)
ms_two_times     a voice in C against a piano in 12/8, whose signature is followed by a C for the singer
ms_dotted_or_plain  12/8 C in every staff: a beat is written dotted or plain, whichever suits, with no 3
ms_alternating   6/8 9/8 printed once in every staff; the bars then change between them with nothing
                 printed, over the end of a line too; bar 6 is all rests and must be marked
ms_dense_piano   three voices on a staff, one from mid-bar (1), a head and a dot for two (2), triplets
                 with no 3 under another voice (3), chords drawn across both staves (4), two voices'
                 stems on one line (5), a voice that comes and goes twice (6), which must be
                 marked; a staff with a grace note and nothing else, its note being on the other (7)
ms_shared_ties   one head for two voices, tied in the upper voice (1), the lower (2), both (3); a tie for the lower
                 voice's longer note (4); two heads side by side, the longer tied over the other's repeats (5, 6)
ms_cut_ties      ties cut by the end of a line that prints the next time after its last barline (2), or key and time (5), and a
                 slur cut there (8); ties moved so that one end is over the middle of its note (1, 4) or stops short (7)
ms_unsure_curves slurs moved so that nothing tells them from ties: one tilted (1), one level and flattened (3)
ms_two_spellings  ties from one spelling of a sound to the other (1, 3-4, 5, 8-9), over a line's end (6-7), and
                 slurs between two such notes (2, 5)
ms_small_notes   small notes that last as long as they look: they finish the bar (1), share a beat with a voice
                 (2), are a voice (3, 7); eight grace notes, as many eighths as the bar holds (4); a new key
                 and time between two repeats (5-6); a clef with its 8 in brackets
ms_chord_ties    ties of a chord moved clear of their notes (1), whole notes tied past another voice's note (2-3),
                 a tie from a grace note and one to a grace note (4), ties over very high notes (6-8)
ms_group_numbers a 3 with no bracket over quarters (1) and over eighths with flags (2); a 6 over notes split between two
                 beams and two staves (3); one head and one dot for two voices (4); a 3 of the left hand's that stands
                 nearer to the four sixteenths above it (5)
ms_whose_rests   a rest in the middle between two staves, its voice stopping early (1); a half rest under a bracketed triplet
                 (2); a rest of three bars while the piano is not shown (3-5); a bar of two beats in 4/4, where the
                 voice only rests (7), which must be marked
ms_octave_between  an octave line between the voice and the piano, nearer the voice, that ends on the next line (2-4): the piano's
ms_unsure_places a clef in a note's place (1), a note moved a little off its line or space (2), an octave line under two voices (3);
                 each must be marked
ms_new_keys      a natural and a sharp in one sign, and a natural and a flat (1); new keys whose naturals come after the new signs
                 (3, 5) and one printed before the barline of a repeat (7); a chord with two sharps that would spell a key (4)
ms_unsure_sign   notes beamed across to the other staff, where the same note had a sharp (1) and had not (2): bar 1 must be marked
ms_near_next_line  a note so low (2) and one so high (7) that they stand nearer to another line of music than to their own
ms_whose_line    two voices with no names over a piano: only one is shown (1-2), both (3-4), only one again (5-6); the page does not
                 say which, so every bar of the first and the last line must be marked for both, and none of the middle one
ms_far_ties      ties moved far from their notes: one of a chord's, the others being in place (1, 3, 5), and one alone (2); a chord
                 with one note tied and a slur over it, which is no second tie (4, 6)
ms_flat_halves   ties cut by a line's end, the half on the next line too flat to tell from a slur by itself (2-3, 5-6), and a slur
                 cut the same way between two other notes (8-9)
ms_cut_short     a bar of three beats in 4/4, as at a repeat (2, 5): where two parts have groups of three eighths with no number, the
                 others having three quarters (2), and where one has (5); an ordinary bar of six eighths and a quarter's rest (3)
ms_far_dots      dotted notes of two violins, so high in the lower (2) and so low in the upper (5) that their dots stand nearer to the other
ms_small_unsure  a small note that begins where nothing else does (2)
"""
import os
import sys

TPC = {"C": 14, "D": 16, "E": 18, "F": 13, "G": 15, "A": 17, "B": 19}
SEMI = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def note(p):
    sharp = p.count("#") - p.count("b")
    return f"<Note><pitch>{12 * (int(p[-1]) + 1) + SEMI[p[0]] + sharp}</pitch><tpc>{TPC[p[0]] + 7 * sharp}</tpc></Note>"


def chord(ps, typ="quarter", roll=0, words=""):
    a = f"<Arpeggio><subtype>0</subtype><userLen1>{roll}</userLen1></Arpeggio>" if roll else ""
    return f"<Chord><durationType>{typ}</durationType>" + words + "".join(note(p) for p in ps.split("+")) + a + "</Chord>"


def grace(p): return f"<Chord><durationType>eighth</durationType><acciaccatura/>{note(p)}</Chord>"


def notes(s, typ="quarter"): return "".join(chord(p, typ) for p in s.split())


REST = "<Rest><durationType>measure</durationType><duration>4/4</duration></Rest>"
DOTTED = "<BarLine><subtype>dotted</subtype></BarLine>"


def staff(n, bars, key, title="", breaks=(), after={}):
    """bars: the inside of each bar; breaks: bars that end a line; after: a frame after that bar"""
    s = f'<Staff id="{n}">'
    if n == 1:
        s += f"<VBox><height>10</height><Text><style>Title</style><text>{title}</text></Text></VBox>"
    for k, b in enumerate(bars, 1):
        s += "<Measure>" + ("<LayoutBreak><subtype>line</subtype></LayoutBreak>" if n == 1 and k in breaks else "") + "<voice>"
        if k == 1:
            s += (f"<KeySig><accidental>{key}</accidental></KeySig>" if key else "") + "<TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>"
        s += b + "</voice></Measure>" + (after.get(k, "") if n == 1 else "")
    return s + "</Staff>"


def part(ids, name, clefs, flags="", brace=0):
    s = "<Part>"
    for k, (i, c) in enumerate(zip(ids, clefs)):
        s += f'<Staff id="{i}"><StaffType group="pitched"><name>stdNormal</name></StaffType>' + (f"<defaultClef>{c}</defaultClef>" if c != "G" else "")
        s += (f'<bracket type="1" span="{brace}" col="0"/><barLineSpan>1</barLineSpan>' if brace and k == 0 else "") + flags + "</Staff>"
    s += f"<trackName>{name}</trackName><Instrument><longName>{name}</longName><trackName>{name}</trackName>"
    return s + "".join(f'<clef staff="{k}">{c}</clef>' for k, c in enumerate(clefs, 1) if c != "G") + '<Channel><program value="0"/></Channel></Instrument></Part>'


def score(parts, staves, style="", space=1.76389):
    return (f'<?xml version="1.0" encoding="UTF-8"?><museScore version="3.02"><Score><Division>480</Division><Style><Spatium>{space}</Spatium>'
            f"<lastSystemFillLimit>0</lastSystemFillLimit>{style}</Style>" + "".join(parts) + "".join(staves) + "</Score></museScore>")


SMALL = 1.55   # the long rest's line comes out just under 0.7 of a space
HIDE = "<hideWhenEmpty>1</hideWhenEmpty>"
out = {}

# --- the "or" staff (G major: its F is sharp though it prints no key), dotted barline, side by side
voice = [notes("G4 A4 B4 C5"), notes("D5 C5") + DOTTED + notes("B4 A4"), notes("G4 B4 D5 B4"), notes("A4 F#4 G4 A4"),
         notes("B4 C5 D5 E5"), notes("D5 C5 B4 A4"), notes("G4 F#4 E4 F#4"), notes("G4 G4 A4 A4"),
         notes("B4 A4 G4 F#4"), notes("G4 A4 B4 G4"), notes("C5 B4 A4 G4"), notes("A4 F#4 D4 G4")]
upper = [notes("B3+D4 B3+D4", "half"), chord("D4+G4", "half") + DOTTED + chord("C4+F#4", "half")] + [notes("B3+G4 C4+F#4", "half")] * 10
lower = [notes("G2 D3", "half"), notes("G2", "half") + DOTTED + notes("D3", "half")] + [notes("G2 D3", "half")] * 10
ossia = [REST] * 5 + [notes("F#5 E5 D5 F#5")] + [REST] * 6
hbox = "<HBox><width>5</width></HBox>"
out["ms_or_staff"] = score(
    [part([1], "Or", "G", HIDE + "<cutaway>1</cutaway>"), part([2], "Voice", "G"), part([3, 4], "Piano", "GF", brace=2)],
    [staff(1, ossia, 1, "Or", (4, 8), {10: hbox}), staff(2, voice, 1), staff(3, upper, 1), staff(4, lower, 1)],
    "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- rolled chords
rolled = "".join(chord("E4+G4+C5+E5", roll=9) for _ in range(4))
low = "".join(chord("C2+G2+E3+C4", roll=9) for _ in range(4))
out["ms_rolled"] = score([part([1, 2], "Piano", "GF", brace=2)], [staff(1, [rolled] * 8, 0, "Rolled", (4,)), staff(2, [low] * 8, 0)])

# --- nothing joins the voice to the piano
out["ms_loose_voice"] = score(
    [part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
    [staff(1, voice[2:10], 1, "Loose", (4,)), staff(2, upper[2:10], 1), staff(3, lower[2:10], 1)],
    "<startBarlineMultiple>0</startBarlineMultiple>")

# --- a long rest
out["ms_long_rest"] = score([part([1], "Flute", "G")], [staff(1, [voice[0], voice[2]] + [REST] * 5 + [voice[3], voice[4]], 1, "Long rest")],
                            "<createMultiMeasureRests>1</createMultiMeasureRests>", space=SMALL)

# --- five verses held on over two bars
held = "".join(f"<Lyrics><no>{v}</no><ticks_f>7/4</ticks_f><ticks>3360</ticks><text>Ah</text></Lyrics>" for v in range(5))
sung = [voice[0], chord("G4", words=held) + notes("A4 B4 A4"), notes("G4 F#4 E4 F#4"), voice[3]] * 2
out["ms_held_verses"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                              [staff(1, sung, 1, "Held", (4,)), staff(2, upper[2:10], 1), staff(3, lower[2:10], 1)])

# --- a voice that divides
second = [REST] * 4 + [notes("G4 A4 B4 C5"), notes("B4 A4 G4 F#4"), notes("E4 D4 C4 D4"), notes("D4 D4 F#4 F#4")] + [REST] * 4
alto = [notes("D4 D4 D4 E4"), notes("F#4 E4 D4 D4")] * 6
out["ms_voice_divides"] = score(
    [part([1, 2], "Soprano", "GG", HIDE, brace=2), part([3], "Alto", "G")],
    [staff(1, [b.replace(DOTTED, "") for b in voice], 1, "Divides", (4, 8)), staff(2, second, 1), staff(3, alto, 1)],
    "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- the small staff (E-flat major)
line = [notes("G4 Bb4 Eb5 D5"), notes("C5 Bb4 Ab4 G4"), notes("F4 G4 Ab4 F4"), notes("G4 F4 Eb4 D4")]
sung = [REST] * 4 + line * 3
easy = [REST] * 12 + [notes("Eb4 G4 Bb4 Bb4"), notes("Ab4 G4 F4 Eb4"), notes("D4 Eb4 F4 D4"), notes("Eb4 D4 C4 Bb3")]
easy_bass = [REST] * 8 + [notes("Eb3 G3 Bb3 G3")] * 4 + [REST] * 4
bells = [grace("A5") + chord("Bb5") + grace("D5") + chord("Eb5") + grace("F#5") + grace("A5") + chord("G5", "half")] * 4
above = bells + [chord("C5+D5+F#5+A5", "half") * 2] + [notes("Bb4+Eb5+G5 Ab4+D5+F5", "half")] * 11
below = [notes("Eb3 Bb2", "half")] * 16


def small(p): return p.replace("<name>stdNormal</name>", "<name>stdNormal</name><small>1</small>")


out["ms_small_staff"] = score(
    [part([1], "Voice", "G", HIDE), small(part([2], "Easier", "G", HIDE)), part([3, 4], "Piano", "GF", brace=2), small(part([5], "Easier bass", "F", HIDE))],
    [staff(1, sung, -3, "Small", (4, 8, 12)), staff(2, easy, -3), staff(3, above, -3), staff(4, below, -3), staff(5, easy_bass, -3)],
    "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- signs of a key, or of a note
def key_sig(k): return f"<KeySig><accidental>{k}</accidental></KeySig>"


def two(a, b): return a + "</voice><voice>" + b


top = [notes("G4 Bb4 Eb5 D5"), notes("C5 Bb4 Ab4 G4"), notes("F4 G4 Ab4 F4"), notes("G4 F4 Eb4 D4"),
       notes("Eb4 G4 Bb4 G4"), notes("F4 Ab4 C5 Ab4"), notes("G4 Bb4 Eb5 Bb4"), notes("Eb4 F4 G4 Eb4"),
       key_sig(2) + notes("F#4 A4 D5 A4"), notes("E4 G4 B4 G4"), notes("D4 F#4 A4 F#4"), notes("E4 C#4 D4 D4"),
       key_sig(0) + notes("F4 A4 C5 A4"), notes("E4 G4 C5 G4"), notes("D4 F4 B4 F4"), notes("C4 E4 G4 C4")]
left = [notes("Eb3 Bb2", "half")] * 4 + [two(notes("E3 E3", "half"), notes("Db3 Db3", "half")), notes("F3 Ab2", "half"),
        two(chord("G3", "half") + chord("Ab3", "half"), chord("A3", "half") + chord("Bb3", "half")), notes("Eb3 Eb2", "half"),
        key_sig(2) + notes("D3 A2", "half"), notes("E3 A2", "half"), notes("D3 F#3", "half"), notes("A2 D3", "half"),
        key_sig(0) + chord("F2+C3+F3", "half") + chord("F2+C3", "half"), notes("C3 E3", "half"), notes("G2 G3", "half"), notes("C3 C2", "half")]
out["ms_key_or_note"] = score([part([1, 2], "Piano", "GF", brace=2)], [staff(1, top, -3, "Key or note", (4, 10)), staff(2, left, -3)])

# --- ordinary piano and voice writing
def to(k, sort, where, moved=""):   # a tie or a slur, to the next chord k quarters away
    return f'<Spanner type="{sort}"><{sort}>{moved}</{sort}><next><location><fractions>{int(k * 2)}/8</fractions></location></next></Spanner>' if where else f'<Spanner type="{sort}"><prev><location><fractions>-{int(k * 2)}/8</fractions></location></prev></Spanner>'


def beat(p, typ="quarter", dots=0, small=0, stem="", tie=None, slur=None, moved=""):
    """tie, slur: (from, to), quarters since the note it comes from and until the one it goes to"""
    n = note(p).replace("<Note>", "<Note>" + ("<small>1</small>" if small else "") + ("".join(
        to(k, "Tie", w, moved) for k, w in zip(tie, (0, 1)) if k) if tie else ""))
    return (f"<Chord>" + (f"<dots>{dots}</dots>" if dots else "") + f"<durationType>{typ}</durationType>" + (f"<small>1</small>" if small else "")
            + ("".join(to(k, "Slur", w, moved) for k, w in zip(slur, (0, 1)) if k) if slur else "")
            + (f"<StemDirection>{stem}</StemDirection>" if stem else "") + n + "</Chord>")


def skip(n, d): return f"<location><fractions>{n}/{d}</fractions></location>"


def rest(typ): return f"<Rest><durationType>{typ}</durationType></Rest>"


def triplet(inside): return "<Tuplet><normalNotes>2</normalNotes><actualNotes>3</actualNotes><baseNote>eighth</baseNote><Number><style>Tuplet</style><text>3</text></Number></Tuplet>" + inside + "<endTuplet/>"


ordinary = [
    (beat("G4", tie=(0, 1)) + beat("G4", tie=(1, 0)) + beat("A4", slur=(0, 1)) + beat("A4", slur=(1, 0)),
     beat("C5", dots=1, tie=(0, 1.5)) + beat("C5", "eighth", tie=(1.5, 0)) + beat("B4", dots=1, slur=(0, 1.5)) + beat("B4", "eighth", slur=(1.5, 0)), notes("C3 G2", "half")),
    (two(notes("D5 E5 F5 D5"), beat("F4", stem="down") + beat("G4", stem="down") + beat("A4", "half", stem="down")), notes("F4 A4", "half"), notes("F3 A3", "half")),
    (two(beat("D5", "eighth") + beat("C5", "eighth") + beat("B4") + beat("A4", "half"),
               beat("B4", "eighth", small=1) + beat("A4", "eighth", small=1) + beat("G4", small=1) + beat("F4", "half", small=1)), notes("G4 B4", "half"), notes("G2 G3", "half")),
    (notes("E5 C5", "half"), two(notes("G4 A4 B4 C5"), skip(1, 2) + beat("E4") + beat("F4")), two(beat("C3", "half") + beat("E3", "half"), skip(5, 8) + beat("G2", "eighth") + beat("C3"))),
    (notes("D5 B4", "half"), two(notes("D5 C5", "half"), beat("B4", "whole")), notes("G2 D3", "half")),
    (notes("C5 G4", "half"), two(triplet(beat("E5", "eighth") + beat("D5", "eighth") + beat("C5", "eighth")) + notes("B4 A4 G4"), notes("G4 F4 E4 D4", "eighth") + beat("C4", "half")), notes("C3 E3", "half")),
    (REST, notes("Eb6 D6 Eb6 D6"), notes("C4 Bb3 A3 G3")),
    (notes("F4 E4", "half"), notes("Ab6 G6 F#6 G6"), notes("B3 C4", "half")),
]
ordinary[0] = (ordinary[0][0], ordinary[0][1], two(beat("C3", "half", tie=(0, 2)) + beat("C3", "half", tie=(2, 0)), beat("C3", stem="down") + beat("G2") + beat("E2") + beat("C2")))
out["ms_ties_voices"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                              [staff(1, [b[0] for b in ordinary], 0, "Ordinary things", (2, 4, 6)), staff(2, [b[1] for b in ordinary], 0), staff(3, [b[2] for b in ordinary], 0)])

# --- a hidden staff while the time changes
def time(n): return f"<TimeSig><sigN>{n}</sigN><sigD>4</sigD></TimeSig>"


def bar_of(n): return f"<Rest><durationType>measure</durationType><duration>{n}/4</duration></Rest>"


played = [notes("C4 E4 G4 E4")] * 4 + [time(3) + notes("C4 E4 G4")] + [notes("D4 F4 A4")] * 3 + [time(4) + notes("C4 E4 G4 E4")] + [notes("D4 F4 B4 G4")] * 3
low = [notes("C3 G2", "half")] * 4 + [time(3) + notes("C3 G2 E3")] + [notes("D3 A2 F3")] * 3 + [time(4) + notes("C3 G2", "half")] + [notes("G2 G3", "half")] * 3
words = [notes("G4 A4 G4 E4")] * 4 + [time(3) + bar_of(3)] + [bar_of(3)] * 3 + [time(4) + notes("G4 A4 G4 E4")] + [notes("F4 A4 B4 G4")] * 3
out["ms_hidden_time"] = score([part([1], "Voice", "G", HIDE), part([2, 3], "Piano", "GF", brace=2)],
                              [staff(1, words, 0, "Hidden", (4, 8)), staff(2, played, 0), staff(3, low, 0)],
                              "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- curves moved by hand
def by(sort, x1, x4, y, segments=1):   # how far its two ends are moved, in spaces
    return "".join(f'<{sort}Segment no="{k}"><o1 x="{x1}" y="{y}"/><o4 x="{x4}" y="{y}"/></{sort}Segment>' for k in range(segments))


def held(p, typ, k, x1, x4, y): return beat(p, typ, tie=(0, k), moved=by("Tie", x1, x4, y)) + beat(p, typ, tie=(k, 0))


def bowed(p, typ, k, x1, x4, y): return beat(p, typ, slur=(0, k), moved=by("Slur", x1, x4, y)) + beat(p, typ, slur=(k, 0))


moved = [
    held("G4", "half", 2, 0, 0, 0.7),
    held("A4", "quarter", 1, 0, 0, 0.6) + bowed("A4", "quarter", 1, 0, 0, 0.2),
    bowed("F4", "half", 2, 0.1, 0, 0.3),
    held("C5", "quarter", 1, 0.6, -0.4, -0.5) + held("D5", "quarter", 1, -0.5, 0.5, -0.4),
    bowed("E5", "half", 2, 0, 0, 0),
    beat("G4", "whole", tie=(0, 4), moved=by("Tie", -0.4, 0, 0.6, 2)),
    beat("G4", "whole", tie=(4, 0)),
    beat("A4", "whole", slur=(0, 4), moved=by("Slur", 0.4, 0, -0.1, 2)),
    beat("A4", "whole", slur=(4, 0)),
    notes("G4 F4", "half"),
]
out["ms_moved_curves"] = score([part([1], "Voice", "G")], [staff(1, moved, 0, "Moved curves", (3, 6, 8))])

either = [
    held("A4", "quarter", 1, -0.3, 0.2, 0.6) + notes("G4 F4"),
    bowed("A4", "quarter", 1, 0.3, -0.3, -0.1) + notes("G4 F4"),
    bowed("F4", "half", 2, 0.3, -0.3, -0.1),
    notes("G4 F4", "half"),
]
out["ms_either_curve"] = score([part([1], "Voice", "G")], [staff(1, either, 0, "Either", ())])

# --- rests
def hung(typ, y): return f'<Rest><offset x="0" y="{y}"/><durationType>{typ}</durationType></Rest>'


def short(s, n):    # the first or last bar lasts n quarters
    k = s.index("<Measure>") if n == 1 else s.rindex("<Measure>")
    return s[:k] + f'<Measure len="{n}/4">' + s[k + 9:]


silent = lambda n: f"<Rest><durationType>measure</durationType><duration>{n}/4</duration></Rest>"
sung = [silent(1), notes("G4 A4 G4 E4"), notes("F4 A4 G4 F4"), notes("E4 G4 E4 D4"), silent(3)]
second = [silent(1), silent(4), silent(4), notes("C3 E3 C3 B2"), notes("C3 C3 C3")]
high = [chord("G4"), two(notes("E5 D5", "half"), hung("quarter", 6.5) + chord("G4") + chord("F4", "half")), notes("D5 C5", "half"),
        two(triplet(notes("E5 D5 C5", "eighth")) + notes("B4 A4 G4"), hung("quarter", 1) + notes("G4 F4 E4")), notes("E4 G4 C5")]
deep = [chord("E3"), notes("C3 G2", "half"), two(hung("quarter", -6.5) + chord("A3") + chord("G3", "half"), notes("F2 C3", "half")), notes("C3 G2", "half"), notes("C3 E3 C3")]
out["ms_rests"] = score([part([1], "Voice", "G"), part([2], "Bass", "F", HIDE), part([3, 4], "Piano", "GF", brace=2)],
                        [short(short(staff(k, b, 0, "Rests", (3,)), 1), 3) for k, b in enumerate((sung, second, high, deep), 1)],
                        "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- two time signatures side by side
def in_time(s, sig): return s.replace("<TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>", sig)


TWELVE = "<TimeSig><sigN>12</sigN><sigD>8</sigD></TimeSig>"
FOR_SINGER = '<Symbol><name>timeSigCommon</name><font>Bravura</font><offset x="-3" y="2"/></Symbol>'
STRETCHED = "<TimeSig><subtype>1</subtype><sigN>4</sigN><sigD>4</sigD><stretchN>2</stretchN><stretchD>3</stretchD></TimeSig>"
whole = "<Rest><durationType>measure</durationType><duration>12/8</duration></Rest>"
singer = ["<Rest><durationType>measure</durationType><duration>4/4</duration></Rest>", notes("G4 A4 G4 E4"), notes("F4 E4", "half"), chord("C4", "whole")]
right = [notes("C5 E5 G5 " * 4, "eighth"), notes("C5 E5 G5 " * 4, "eighth"), whole, notes("B4 D5 F5 C5 E5 G5 " * 2, "eighth")]
left = ["".join(beat(p, dots=1) for p in "C3 G2 C3 G2".split())] * 2 + [whole] + ["".join(beat(p, dots=1) for p in "G2 C3 G2 C3".split())]
out["ms_two_times"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                            [in_time(staff(1, singer, 0, "Two times"), STRETCHED), in_time(staff(2, right, 0), TWELVE + FOR_SINGER), in_time(staff(3, left, 0), TWELVE + FOR_SINGER)],
                            "<systemHeaderTimeSigDistance>5</systemHeaderTimeSigDistance>")

# --- bars that change between two time signatures printed once
def eighths(n, shown=0): return f"<TimeSig>{'' if shown else '<visible>0</visible>'}<sigN>{n}</sigN><sigD>8</sigD><showCourtesySig>0</showCourtesySig></TimeSig>"


def sign(name, x, y): return f'<Symbol><name>{name}</name><font>Bravura</font><offset x="{x}" y="{y}"/></Symbol>'


def dotted(s, typ="quarter"): return "".join(beat(p, typ, dots=1) for p in s.split())


def empty(n): return f"<Rest><durationType>measure</durationType><duration>{n}/8</duration></Rest>"


NINE = sign("timeSig9", -3, 1) + sign("timeSig8", -3, 3)
lengths = [6, 9, 6, 9, 6, 6, 9, 9]
tune = [dotted("G4 E4"), notes("G4 A4 B4 C5 B4 A4 G4 F4 E4", "eighth"), dotted("F4", "half"), empty(9), dotted("A4 G4"), empty(6), dotted("G4 A4 B4"), dotted("C5", "half") + dotted("C5")]
over = [notes("C5 E5 G5 " * 2, "eighth"), notes("C5 E5 G5 " * 3, "eighth"), two(dotted("D5 B4"), dotted("G4", "half")), notes("D5 F5 A5 " * 3, "eighth"),
        dotted("C5 E5"), empty(6), two(dotted("E5 D5 C5"), dotted("G4", "half") + dotted("E4")), dotted("E5 D5 C5")]
under = [dotted("C3", "half"), dotted("C3 G2 C3"), dotted("G2 G3"), dotted("D3 A2 D3"), notes("C3 E3 G3 " * 2, "eighth"), empty(6), dotted("C3 G2 C3"), dotted("C3", "half") + dotted("C3")]


def changing(n, bars, title=""):
    was, inside = 6, []
    for now, b in zip(lengths, bars):
        inside.append((eighths(now) if now != was else "") + b)
        was = now
    return in_time(staff(n, inside, 0, title, (4,)), eighths(6, 1) + NINE)


out["ms_alternating"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                              [changing(1, tune, "Alternating"), changing(2, over), changing(3, under)], "<systemHeaderTimeSigDistance>5</systemHeaderTimeSigDistance>")

# --- 12/8 and C together: any beat may be written dotted or plain, with no 3 printed
def quiet(inner): return ("<Tuplet><numberType>2</numberType><bracketType>2</bracketType><normalNotes>2</normalNotes><actualNotes>3</actualNotes><baseNote>eighth</baseNote></Tuplet>" + inner + "<endTuplet/>")


def thirds(s): return "".join(quiet(notes(" ".join(b), "eighth")) for b in zip(*[iter(s.split())] * 3))


def held(p): return quiet(beat(p, "quarter", dots=1))


def limp(a, b): return quiet(beat(a, "quarter") + beat(b, "eighth"))


C = "<TimeSig><subtype>1</subtype><sigN>4</sigN><sigD>4</sigD></TimeSig>"
TWELVE = sign("timeSig1", -4.4, 1) + sign("timeSig2", -3.2, 1) + sign("timeSig8", -3.8, 3)
tune = [notes("G4 A4 B4 C5", "eighth") + notes("D5 E5", "quarter"), limp("C5", "B4") + held("A4") + notes("G4", "half"), "<Rest><durationType>measure</durationType><duration>4/4</duration></Rest>",
        beat("E5", "half", dots=1) + limp("D5", "C5"), notes("C5", "whole")]
over = [thirds("C5 E5 G5 C5 E5 G5 D5 F5 A5 D5 F5 A5"), held("C5") + thirds("E5 G5 C5") + held("B4") + held("D5"), notes("C5 D5 E5 F5", "quarter"),
        thirds("C5 E5 G5") + notes("C5 D5", "eighth") + thirds("E5 G5 C5") + notes("E5", "quarter"), notes("G4", "whole")]
under = [held("C3") + held("G3") + held("D3") + held("F3"), thirds("C3 E3 G3 C3 E3 G3 G2 B2 D3 G2 B2 D3"), notes("C3 G2 C3 F2", "quarter"),
         notes("C3 E3", "half"), notes("C3", "whole")]


def dotted_or_plain(n, bars, title=""): return in_time(staff(n, bars, 0, title, (3,)), C + TWELVE)


out["ms_dotted_or_plain"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                                  [dotted_or_plain(1, tune, "Dotted or plain"), dotted_or_plain(2, over), dotted_or_plain(3, under)], "<systemHeaderTimeSigDistance>6</systemHeaderTimeSigDistance>")

# --- piano music in three and four voices: a voice that comes and goes without a rest, two that
# point the same way, a head and its dot for two, triplets with no 3, a chord drawn across both staves
def hollow_flag(p, up):    # an eighth whose stem runs up into the other staff's chord, its flag not printed
    return (f"<Chord><durationType>eighth</durationType><Stem><userLen>{up}</userLen><autoplace>0</autoplace></Stem><Hook><visible>0</visible></Hook>"
            f"<StemDirection>up</StemDirection>{note(p)}</Chord>")


dense = [
    # the third voice begins on the third beat, its stems over the first's
    two(two(notes("G5 E5", "half"), rest("eighth") + notes("C5 B4 C5", "eighth") + notes("G4 A4", "quarter")), skip(1, 2) + notes("C5 B4", "quarter")),
    two(beat("E5", "half", dots=1) + notes("D5", "quarter"), notes("E5 C5 B4 C5 A4 C5 B4 G4", "eighth")),
    two(notes("C6 B5", "half"), thirds("E5 G5 E5 D5 F5 D5 E5 G5 E5 D5 F5 D5")),
    "".join(rest("eighth") + beat(p, "eighth", stem="up") for p in "C4 D4 E4 D4".split()),
    two(two(notes("E5 F5", "half"), notes("G4", "whole")), notes("C5", "half")),
    two(notes("G5 F5 E5 D5"), skip(1, 4) + notes("A4") + skip(1, 4) + notes("F4")),
    two(notes("G5 F5 E5 D5"), skip(1, 2) + notes("C5", "half")),
]
bass = [
    two(notes("C3 G3 E3 G3", "quarter"), notes("C3", "half")),
    two(notes("A2 E3 C3 E3", "quarter"), beat("A2", "half", dots=1)),
    notes("C3 G2 C3 G2", "quarter"),
    two("".join(rest("eighth") + hollow_flag(p, 7) for p in "G3 F3 G3 F3".split()), notes("C3 G2 C3 G2", "quarter")),
    notes("C3 G2", "half"),
    notes("C3 G2 C3 G2"),
    grace("G3") + chord("E4", "whole", words="<staffMove>-1</staffMove>"),
]
melody = [notes("E5 D5 C5 B4", "quarter"), notes("C5", "whole"), notes("G4 G4 G4 G4", "quarter"), notes("E4 F4", "half"), notes("C5", "whole"), notes("G4 A4 G4 F4"), notes("E4", "whole")]
out["ms_dense_piano"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                              [staff(1, melody, 0, "Dense piano", (3,)), staff(2, dense, 0), staff(3, bass, 0)])

# --- ties on a note that two voices share: the side of the curve says whose it is
def tied(p, typ, k): return beat(p, typ, tie=(0, k)) + beat(p, typ, tie=(k, 0))


shared = [
    two(tied("C5", "quarter", 1) + notes("D5 E5"), notes("C5 C5 B4 A4")),
    two(notes("C5 C5 D5 E5"), tied("C5", "quarter", 1) + notes("B4 A4")),
    two(tied("C5", "quarter", 1) + notes("D5 E5"), tied("C5", "quarter", 1) + notes("B4 A4")),
    two(notes("A4 C5 E5 C5", "eighth") + notes("D5 E5"), tied("A4", "quarter", 1) + notes("B4 G4")),
    two(tied("B4", "half", 2), notes("B4 B4 B4 G4")),
    two(notes("A4 A4 A4 C5"), tied("A4", "half", 2)),
]
out["ms_shared_ties"] = score([part([1], "Piano", "G")], [staff(1, shared, 0, "Shared ties", (3,))])

# --- ties cut by the end of a line, before the time, or key and time, printed for the next
def over(p, typ, k, kind, dots=0): return beat(p, typ, dots=dots, **{kind: (0, k)})


def back(p, typ, k, kind, dots=0): return beat(p, typ, dots=dots, **{kind: (k, 0)})



def nudged(p, typ, k, x1, x4, y): return beat(p, typ, tie=(0, k), moved=by("Tie", x1, x4, y)) + beat(p, typ, tie=(k, 0))


cut = [
    nudged("A4", "half", 2, 0.75, 0.25, 0.35),
    notes("C5 B4") + over("A4", "half", 2, "tie"),
    time(3) + back("A4", "half", 2, "tie") + notes("B4"),
    nudged("E5", "quarter", 1, -0.25, -0.1, -0.35) + notes("D5"),
    notes("E5") + over("D5", "half", 2, "tie"),
    key_sig(-2) + time(4) + back("D5", "quarter", 2, "tie") + notes("C5 Bb4 A4"),
    nudged("G4", "half", 2, 1.2, 0, 0),
    notes("F4 G4") + over("A4", "half", 2, "slur"),
    key_sig(0) + time(3) + back("A4", "quarter", 2, "slur") + notes("G4 F4"),
    notes("G4 E4 C4"),
]
out["ms_cut_ties"] = score([part([1], "Voice", "G")], [staff(1, cut, 0, "Cut ties", (2, 5, 8))])

# Slurs between equal notes moved by hand so that nothing on the page tells them from ties: these are marked
def bent(p, typ, k, x1, x4, y1, y4, flat=0):
    moved = f'<SlurSegment no="0"><o1 x="{x1}" y="{y1}"/><o2 x="0" y="{-flat}"/><o3 x="0" y="{-flat}"/><o4 x="{x4}" y="{y4}"/></SlurSegment>'
    return beat(p, typ, slur=(0, k), moved=moved) + beat(p, typ, slur=(k, 0))


unsure = [
    bent("F4", "half", 2, 0.3, -0.3, 0.15, 0),
    notes("G4 F4", "half"),
    bent("F4", "quarter", 1, 0.3, -0.3, 0, 0, 0.4) + notes("G4 F4"),
    notes("G4 F4", "half"),
]
out["ms_unsure_curves"] = score([part([1], "Voice", "G")], [staff(1, unsure, 0, "Unsure", ())])

# --- one sound spelled two ways, a step apart on the staff
spelt = [
    over("Ab4", "half", 2, "tie") + back("G#4", "half", 2, "tie"),
    over("Ab4", "half", 2, "slur") + back("G#4", "half", 2, "slur"),
    notes("C5 B4") + over("D#5", "half", 2, "tie"),
    back("Eb5", "half", 2, "tie") + notes("D5 C5"),
    over("C#5", "quarter", 1, "tie") + back("Db5", "quarter", 1, "tie") + over("F#4", "quarter", 1, "slur") + back("Gb4", "quarter", 1, "slur"),
    notes("C5 A4") + over("Bb4", "half", 2, "tie"),
    back("A#4", "half", 2, "tie") + notes("B4 C5"),
    over("Gb4", "whole", 4, "tie"),
    back("F#4", "whole", 4, "tie"),
]
out["ms_two_spellings"] = score([part([1], "Voice", "G")], [staff(1, spelt, 0, "Two spellings", (3, 6))])

# --- small notes that last as long as they look, among grace notes that do not; an end of a repeat, a new key and
# time, and the start of the next; a clef with its 8 in brackets
def tiny(s, typ="quarter", dots=0): return "".join(beat(p, typ, dots=dots, small=1) for p in s.split())


def crowd(s): return "".join(grace(p.split("/")[0]) + chord(p.split("/")[1], "eighth") for p in s.split())


SMALL_NOTES = [
    notes("E5 D5") + tiny("C5 B4 A4 G4", "eighth"),
    two(notes("A4") + beat("C5") + notes("B4", "half"), skip(1, 4) + tiny("A4 G4", "eighth")),
    two(notes("E5 D5 C5 B4"), tiny("G4", "half", 1) + tiny("F4")),
    crowd("D5/C5 E5/D5 F5/E5 G5/F5 F5/E5 E5/D5 D5/C5 C5/B4"),
    notes("A4 B4") + notes("C5", "half"),
    key_sig(2) + time(3) + notes("D5 E5 F#5"),
    two(notes("D5", "half") + notes("C#5"), tiny("A4 G4 F#4 E4", "eighth") + tiny("E4")),
    notes("D5", "half") + rest("quarter"),
]


def repeated(s, end, start):   # a repeat ends with bar `end`, the next begins with bar `start`
    bars = s.split("<Measure>")
    bars[end] = "<endRepeat>2</endRepeat>" + bars[end]
    bars[start] = "<startRepeat/>" + bars[start]
    return "<Measure>".join(bars)


out["ms_small_notes"] = score([part([1], "Tenor", ["G8vbp"])], [repeated(staff(1, SMALL_NOTES, 0, "Small notes", (3,)), 5, 6)])

# A small note that begins where nothing else does: the page does not say what it is, so it is marked
out["ms_small_unsure"] = score([part([1], "Voice", "G")], [staff(1, [notes("C5 D5 E5 C5"), two(notes("C5", "half") + notes("B4", "half"), skip(3, 4) + tiny("G4")), notes("C5", "whole")], 0, "Unsure", ())])

# --- ties inside chords moved clear of their notes, whole notes tied past another voice's note, ties to and from
# grace notes, and ties over notes so high that the line of music above is the nearer one
def joined(typ, k, pitches, x1=0, x4=0):   # pitches: "G4:1 B4:1 D5", the spaces its curve is moved down
    first, second = "", ""
    for p in pitches.split():
        p, _, y = p.partition(":")
        first += note(p).replace("<Note>", "<Note>" + to(k, "Tie", 1, by("Tie", x1, x4, y) if y else ""))
        second += note(p).replace("<Note>", "<Note>" + to(k, "Tie", 0))
    return tuple(f"<Chord><durationType>{typ}</durationType>{n}</Chord>" for n in (first, second))


def near_grace(kind, p, inside):   # a grace note with one end of a tie
    return f"<Chord><durationType>{'16th' if kind == 'grace16' else 'eighth'}</durationType><{kind}/>{note(p).replace('<Note>', '<Note>' + inside)}</Chord>"


def tie_end(tag, where=""): return f'<Spanner type="Tie">{"<Tie/>" if tag == "next" else ""}<{tag}><location>{where}</location></{tag}></Spanner>'


def with_ends(p, typ, inside): return chord(p, typ).replace("<Note>", "<Note>" + inside)


first, second = joined("half", 2, "A4 C5:-1 E5:-1 G5:-1")
chord_ties = [
    first + second,
    two(notes("C5 B4 G4 A4"), over("G4", "whole", 4, "tie")),
    two(notes("B4 G4 A4 B4"), back("G4", "whole", 4, "tie")),
    near_grace("grace16", "A4", "") + near_grace("grace16", "C5", tie_end("next"))
    + with_ends("C5", "half", tie_end("prev", "<grace>1</grace>") + tie_end("next", "<fractions>1/2</fractions><grace>0</grace>"))
    + near_grace("appoggiatura", "C5", tie_end("prev", "<fractions>-1/2</fractions>")) + notes("B4", "half"),
    notes("G4 A4 B4 C5"),
    notes("E7") + over("F7", "half", 2, "tie") + back("F7", "quarter", 2, "tie"),
    notes("D7 E7") + over("F7", "half", 2, "tie"),
    back("F7", "half", 2, "tie") + notes("E7 D7"),
]
out["ms_chord_ties"] = score([part([1], "Voice", "G")], [staff(1, chord_ties, 0, "Chord ties", (5,))])

# --- numbers of triplets and their like that stand far from their notes or have no beam to stand by
def group(n, normal, base, inside, more=""):
    return (f"<Tuplet><bracketType>2</bracketType>{more}<normalNotes>{normal}</normalNotes><actualNotes>{n}</actualNotes><baseNote>{base}</baseNote>"
            f"<Number><style>Tuplet</style><text>{n}</text></Number></Tuplet>{inside}<endTuplet/>")


def set_as(p, typ, inside): return f"<Chord>{inside}<durationType>{typ}</durationType>{note(p)}</Chord>"


def flagged(s): return "".join(set_as(p, "eighth", "<BeamMode>no</BeamMode>") for p in s.split())


def split_six(low, high):   # three on the lower staff, three on the upper, a beam for each three
    a, b = low.split(), high.split()
    return group(6, 4, "16th", "".join(set_as(p, "16th", "") for p in a)
                 + "".join(set_as(p, "16th", ("<BeamMode>begin</BeamMode>" if k == 0 else "") + "<staffMove>-1</staffMove>") for k, p in enumerate(b)))


HIDDEN = "<Rest><visible>0</visible><durationType>{}</durationType></Rest>"
numbers_up = [
    group(3, 2, "quarter", notes("G4 A4 B4")) + group(3, 2, "quarter", notes("C5 B4 A4")),
    "".join(group(3, 2, "eighth", flagged(s)) for s in ("G4 A4 B4", "C5 D5 C5")) + notes("B4", "half"),
    HIDDEN.format("half") + notes("E5 D5"),
    two(beat("D5", "eighth", dots=1, stem="up") + beat("B4", "eighth", dots=1, stem="up") + beat("C5", "eighth", stem="up") + beat("G4", "half", stem="up"),
        beat("D5", "16th", stem="down").replace("<Chord>", '<Chord><offset x="-2.4" y="0"/>') + beat("G4", "16th", stem="down") + beat("D4", "16th", stem="down")),
    two(notes("E5 D5 C5 B4"), notes("E5 B4 G4 E4 D5 B4 G4 D4 C5 G4 E4 C4 B4 G4 D4 B3", "16th")),
]
numbers_down = [
    notes("C3 G2", "half"),
    notes("C3 G2", "half"),
    split_six("C3 E3 G3", "C4 E4 G4") + split_six("D3 G3 B3", "D4 F4 B4") + notes("C3 G2"),
    beat("B2", "eighth") + rest("16th") + notes("D4 B3 G3", "16th") + rest("eighth") + notes("G2", "half"),
    "".join(group(3, 2, "eighth", notes(s, "eighth"), "<direction>1</direction>") for s in ("C3 G3 E3", "G2 D3 B2", "C3 G3 E3", "G2 D3 B2")),
]
out["ms_group_numbers"] = score([part([1, 2], "Piano", "GF", brace=2)],
                                [staff(1, numbers_up, 0, "Numbers", (2, 4)), staff(2, numbers_down, 0)])

# --- rests: whose, how long, and of staves that are not shown
def lasting(s, k, n):    # bar k lasts n quarters, whatever the time signature says
    return s[:(at := [i for i in range(len(s)) if s.startswith("<Measure>", i)][k - 1])] + f'<Measure len="{n}/4">' + s[at + 9:]


def bare(inside): return group(3, 2, "eighth", inside).replace("<bracketType>2<", "<bracketType>1<")


rests_sung = [notes("G4 A4 G4 E4"), notes("F4 A4 G4 F4"), REST, REST, REST, notes("E4 G4 E4 D4"), silent(2), notes("G4 E4 D4 C4")]
rests_high = [two(beat("G5", "eighth", stem="up") + rest("eighth") + beat("G5", stem="up") + beat("E5", "half", stem="up"),
                  hung("quarter", 4.3) + notes("E4 G4") + HIDDEN.format("quarter")),
              notes("D5 C5", "half"), REST, REST, REST, REST, notes("E5 D5"), notes("E5 D5 C5 B4")]
rests_deep = [notes("C3") + beat("G2", "eighth") + rest("eighth") + notes("C3 G2"),
              two(rest("quarter") + "".join(bare(rest("eighth") + notes(x, "eighth")) for x in ("C4 D4", "B3 D4", "A3 D4")), notes("F2") + rest("quarter") + rest("half")),
              REST, REST, REST, REST, notes("C3 G2"), notes("C3 G2", "half")]
out["ms_whose_rests"] = score([part([1], "Voice", "G", HIDE), part([2, 3], "Piano", "GF", HIDE, brace=2)],
                              [lasting(staff(k, b, 0, "Whose rests", (2, 6)), 7, 2) for k, b in enumerate((rests_sung, rests_high, rests_deep), 1)],
                              "<createMultiMeasureRests>1</createMultiMeasureRests><hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>", space=SMALL)

# --- octave lines between two staves, clefs in a note's place, notes moved by hand
def octave(sort, bars, y=0.0):   # a line over (or under) so many bars, its first piece y spaces lower
    moved = f'<Segment><subtype>1</subtype><offset x="0" y="{y}"/><off2 x="0" y="0"/></Segment>' if y else ""
    return f'<Spanner type="Ottava"><Ottava><subtype>{sort}</subtype>{moved}</Ottava><next><location><measures>{bars}</measures></location></next></Spanner>'


def octave_end(bars): return f'<Spanner type="Ottava"><prev><location><measures>-{bars}</measures></location></prev></Spanner>'
def clef_change(c): return f"<Clef><concertClefType>{c}</concertClefType><transposingClefType>{c}</transposingClefType></Clef>"
def put(p, typ, x, y): return chord(p, typ).replace("<Chord>", f'<Chord><offset x="{x}" y="{y}"/>')


lines_sung = [notes("G4 A4 G4 E4"), REST, REST, notes("F4 A4 G4 F4"), notes("E4 G4 E4 D4"), notes("G4 E4 D4 C4")]
lines_high = [notes("E5 D5 C5 G4"), octave("8va", 3, -4.5) + notes("E6 G6 C7 G6"), notes("D6 F6 B6 F6"), notes("E6 D6 C6 B5"),
              octave_end(3) + notes("C5 E5 G5 E5"), notes("E5 D5 C5 C5")]
lines_deep = [notes("C3 G2", "half"), notes("C3 E3", "half"), notes("G2 G3", "half"), notes("C3 C3", "half"),
              notes("C3 E3", "half"), notes("G2 C3", "half")]
out["ms_octave_between"] = score([part([1], "Voice", "G"), part([2, 3], "Piano", "GF", brace=2)],
                                 [staff(1, lines_sung, 0, "Octave line", (3,)), staff(2, lines_high, 0), staff(3, lines_deep, 0)])
placed_high = [notes("D4 E4", "16th") + clef_change("F") + notes("B3 G3 B3 G3 B3 A3 G3", "eighth"), clef_change("G") + notes("E5 G5 C5 G4"), notes("D5 F5 B4 F4"), notes("E5 D5 C5 B4")]
placed_deep = [notes("C3 G2 C3") + clef_change("G") + rest("quarter"), put("C4", "quarter", 0, -0.4) + notes("E4 G4 C4"),
               clef_change("F") + octave("8vb", 1) + two(notes("C3 G2", "half"), notes("C2", "whole")), octave_end(1) + notes("C3 G2", "half")]
out["ms_unsure_places"] = score([part([1, 2], "Piano", "GF", brace=2)], [staff(1, placed_high, 0, "Unsure places"), staff(2, placed_deep, 0)])

# --- signs that are two in one, naturals after a new key, a key before a repeat
def signed(p, typ, sign):
    return chord(p, typ).replace("<Note>", f"<Note><Accidental><role>1</role><subtype>accidental{sign}</subtype></Accidental>")


def across(p, move): return chord(p, "eighth", words=f"<staffMove>{move}</staffMove>" if move else "")


AGAIN = "<startRepeat/>"
keys_high = [notes("F##5", "quarter") + signed("F#5", "quarter", "NaturalSharp") + notes("Bbb4") + signed("Bb4", "quarter", "NaturalFlat"), notes("G#5 A5 F#5 E5"),
             key_sig(1) + notes("F#5 C5 G5 D5"), notes("B4") + chord("C#5+F#5") + notes("C#5 B4"), key_sig(-3) + notes("Bb4 Eb5 Ab4 F5"), notes("G4 Ab4 Bb4 Eb5"),
             key_sig(-1) + notes("Bb4 E5 A4 F5"), notes("E5 Bb4 A4 F4")]
keys_low = [notes("G#3 A3", "half"), notes("B2 E3", "half"), key_sig(1) + notes("G3 F#3", "half"), notes("C3 G2", "half"), key_sig(-3) + notes("Eb3 Ab2", "half"),
            notes("Bb2 Eb3", "half"), key_sig(-1) + notes("F3 E3", "half"), notes("C3 F2", "half")]
keyed = [staff(1, keys_high, 4, "New keys", (4,)), staff(2, keys_low, 4)]
for k, st in enumerate(keyed):
    at = [i for i in range(len(st)) if st.startswith("<voice>", i)][6]
    keyed[k] = st[:at] + AGAIN + st[at:]
out["ms_new_keys"] = score([part([1, 2], "Piano", "GF", brace=2)], keyed, "<keySigNaturals>2</keySigNaturals>")
sign_high = [notes(first) + across("E4", 0) + across("G4", 0) + across("F4", 0) + across("E4", 0) for first in ("C#4 E4", "D4 E4")]
sign_low = [notes("A2 E2") + across("A2", 0) + across("E4", -1) + across("C4", 0) + across("A2", 0)] * 2
out["ms_unsure_sign"] = score([part([1, 2], "Piano", "GF", brace=2)], [staff(1, sign_high, 0, "Unsure sign"), staff(2, sign_low, 0)])

# --- a note nearer to another line of music; two voices with no names, of which one is shown
CLOSE = "<minSystemDistance>6.5</minSystemDistance><maxSystemDistance>6.5</maxSystemDistance><enableVerticalSpread>0</enableVerticalSpread>"
near = [notes("E5 D5 C5 B4"), notes("G4 C4 D3 C4"), notes("G4 A4 B4 C5"), notes("B4 A4 G4 F4"), notes("E5 D5 C5 B4"), notes("G4 A4 B4 C5"), notes("C5 D5 A6 D5"), notes("C5", "whole")]
out["ms_near_next_line"] = score([part([1], "Violin", "G")], [staff(1, near, 0, "Near the next line", (3, 6))], CLOSE)
dots_up = [notes("E5 D5 C5 B4"), notes("C5", "whole"), notes("G4 A4 B4 C5"), notes("B4 A4 G4 F4"), notes("G4") + beat("D3", "quarter", dots=1) + notes("E4", "eighth") + notes("C4"), notes("C5", "whole")]
dots_down = [notes("G4 F4 E4 D4"), notes("C5") + beat("A6", "quarter", dots=1) + notes("C6", "eighth") + notes("D5"), notes("E4 F4 G4 E4"), notes("G4 F4 E4 D4"), notes("G4", "whole"), notes("E4", "whole")]
out["ms_far_dots"] = score([part([1], "Violin I", "G"), part([2], "Violin II", "G")], [staff(1, dots_up, 0, "Far dots", (3,)), staff(2, dots_down, 0)])
one = [notes("E5 D5 C5 B4"), notes("C5 D5", "half"), notes("E5 D5 C5 D5"), notes("E5", "whole"), REST, REST]
other = [REST, REST, notes("C5 B4 A4 B4"), notes("C5", "whole"), notes("G4 A4 B4 C5"), notes("C5", "whole")]
out["ms_whose_line"] = score([part([1], "", "G", HIDE), part([2], "", "G", HIDE), part([3, 4], "Piano", "GF", brace=2)],
                             [staff(1, one, 0, "Whose line", (2, 4)), staff(2, other, 0), staff(3, [notes("C4 E4 G4 E4")] * 6, 0), staff(4, [notes("C3 G2", "half")] * 6, 0)],
                             "<hideEmptyStaves>1</hideEmptyStaves><dontHideStavesInFirstSystem>0</dontHideStavesInFirstSystem>")

# --- ties moved farther than that: one of a chord's while the others lie at their notes, one alone; an end pulled in
def slurred(typ, k, pitches):   # the same chord twice, its first note tied, a slur over both
    first, second = joined(typ, k, pitches)
    return (first.replace("</durationType>", "</durationType>" + to(k, "Slur", 1), 1), second.replace("</durationType>", "</durationType>" + to(k, "Slur", 0), 1))


def one_tied(typ, k, pitches):   # only the lowest note of a slurred chord is tied
    low, *rest = pitches.split()
    first, second = slurred(typ, k, low)
    return first.replace("</Chord>", "".join(map(note, rest)) + "</Chord>"), second.replace("</Chord>", "".join(map(note, rest)) + "</Chord>")


away = [
    "".join(joined("half", 2, "F4 A4 C5:-4")),
    nudged("G4", "half", 2, 0, 0, 3.4),
    "".join(joined("half", 2, "F4:0 A4:0 C5:-2.5")),
    "".join(one_tied("quarter", 1, "F4 A4 C5")) + notes("G4 A4"),
    "".join(joined("half", 2, "E4:4 G4 B4")),
    "".join(one_tied("eighth", 0.5, "G4 C5")) + notes("D5 C5 B4"),
    notes("C5", "whole"),
]
out["ms_far_ties"] = score([part([1], "Piano", "G")], [staff(1, away, 0, "Far ties", (3,))])

# --- ties cut by a line's end, one half drawn flat
def halved(p, typ, k, flat):    # the tie's second half is so many spaces flatter than it was drawn
    return beat(p, typ, tie=(0, k), moved="<TieSegment no=\"0\"/>" + f'<TieSegment no="1"><o2 x="0" y="{flat}"/><o3 x="0" y="{flat}"/></TieSegment>')


flat_halves = [
    notes("G4 A4 B4 C5"),
    notes("C5 B4") + halved("A4", "half", 2, -0.35),
    back("A4", "half", 2, "tie") + notes("B4 G4"),
    notes("E5 D5 C5 B4"),
    notes("C5 B4") + halved("E5", "half", 2, 0.35),
    back("E5", "half", 2, "tie") + notes("D5 C5"),
    notes("G4 A4 B4 C5"),
    notes("C5 B4") + over("A4", "half", 2, "slur"),
    back("F4", "half", 2, "slur") + notes("G4 E4"),
]
out["ms_flat_halves"] = score([part([1], "Voice", "G")], [staff(1, flat_halves, 0, "Flat halves", (2, 5, 8))])

# --- a bar cut short at a repeat, with triplets that have no number
def threes(s): return "".join(group(3, 2, "eighth", notes(" ".join(b), "eighth"), "<numberType>2</numberType>") for b in zip(*[iter(s.split())] * 3))


short_top = [notes("C5 B4 A4 G4"), threes("G4 A4 B4 C5 D5 E5") + notes("F5"), notes("C5 D5 E5 D5 C5 B4", "eighth") + rest("quarter"), notes("C5 B4 A4 G4"),
             notes("C5 D5 E5"), notes("C5", "whole")]
short_mid = [notes("G4 G4 F4 E4"), threes("E4 F4 G4 A4 B4 C5") + notes("D5"), notes("G4 F4 E4 D4"), notes("G4 G4 F4 E4"), notes("E4 F4 G4"), notes("E4", "whole")]
short_low = [notes("C4 D4 F4 C4"), notes("C4 G4 B4"), notes("C4 D4 E4 F4"), notes("C4 D4 F4 C4"), threes("C4 D4 E4 F4 G4 A4") + notes("B4"), notes("C4", "whole")]
short_deep = [notes("C3 G3 F3 C3"), notes("C3 E3 G3"), notes("C3", "whole"), notes("C3 G3 F3 C3"), notes("C3 E3 G3"), notes("C3", "whole")]
out["ms_cut_short"] = score([part([k], n, c) for k, (n, c) in enumerate((("Violin I", "G"), ("Violin II", "G"), ("Viola", "G"), ("Cello", "F")), 1)],
                            [lasting(lasting(staff(k, b, 0, "Cut short", (3,)), 5, 3), 2, 3) for k, b in enumerate((short_top, short_mid, short_low, short_deep), 1)])

if __name__ == "__main__":
    for name, text in out.items():
        with open(os.path.join(sys.argv[1], name + ".mscx"), "w", encoding="utf-8") as f:
            f.write(text)
