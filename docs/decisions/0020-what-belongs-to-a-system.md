# 0020 - What belongs to a system is told by where it stands, when no line joins it

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

In 71 of 1,349 songs the bars or the parts were counted out of step with the
engraver's own file. From there on every bar is wrong, and most of those bars add
up, so nobody was told: these songs held 45% of the unmarked wrong bars of all the
songs. Each cause was looked at on the page.

## Decision

1. **A barline broken off between two staves is one barline** when both its ends
   are in the same gap between staves: MuseScore leaves out the piece that a word
   or a dynamic would cross. (Most of the songs that were a bar short.)
2. **A rolled chord's wavy line does not tell which way the page is turned.** It is
   set sideways on an upright page; with enough of them whole pages were turned on
   their side and lost.
3. **A staff over a few bars only, without a clef, belongs to the system whose
   barlines it stands at** ("or...", "oppure"); of two, the nearer. It is a part
   of its own that rests elsewhere. It is read with the clef and key of the staff
   beside it, and marked, because the page does not print them.
4. **A single staff above a braced pair, with nothing joining them**, is one system
   with it when both are equally wide and all their barlines stand at the same
   places, at least two of them before the last. Two staves that are alike are never
   joined this way: a page of exercises can line up by chance.
5. **Systems can stand side by side**; they are read from left to right.
6. **A dotted barline divides a bar, not the music**, when the music on both sides
   of it makes one bar of the time signature on some staff and neither side is a
   whole bar on any. Otherwise it is a barline like any other.
7. **A one-staff part that turns into two staves of the same clef, braced, has
   divided**: it is the same part, and one staff again after.
8. **Staves are found tightest first**, and five lines further apart than any
   staff's, on a short stretch, are not a staff: five verses held on a note draw
   exactly that.
9. **A part is also known by the size of its staff.** On a staff with a fair share
   of full-size heads small ones are grace notes, unless they stand over or under
   the others beat for beat, or are spaced as widely.
10. **A key's signs are packed together, in their order, and begin at the same place
   on every staff.** Naturals alone cancel a key only if they spell it. Other
   accidentals belong to notes, also beyond a second voice's notes on the same beat.

## Consequences

- Run whole on the four collections: songs 91.66% -> 93.20% of notes right, unmarked
  wrong bars 16,155 -> 8,254 (408 songs better, 20 worse, most by a note or a bar);
  quartets 2,495 -> 2,036, Mozart 159 -> 154, Beethoven 260 -> 250. Hairpins,
  dynamics, LilyPond and the small MuseScore set: no worse.
- Songs that were not looked at gained little (3.09% -> 2.96% of bars wrong and
  unmarked): these rules mend scores that were broken, not the ordinary mistakes.
- *L'absence* (Grandval), *Frühlingslied* and *In April Mood* score lower: hidden
  staves or dashed barlines the original counts otherwise. *Hymne à Vénus* scores
  lower only because `compare.py` loses its place; bar against bar it has 24 wrong
  bars, 28 before.
- A song with no barlines printed (Warlock, *Along the Stream*, *Heracleitus*) is
  read as one bar a line, and each is marked.
- Where the engraver's file holds a staff that is never printed, or a barline hidden
  from the page, the two still disagree. The page is read as it is printed.
- The dotted line itself is not written into the MusicXML or drawn in Compare.
- `ms_or_staff`, `ms_rolled`, `ms_loose_voice`, `ms_long_rest`, `ms_held_verses`,
  `ms_voice_divides`, `ms_small_staff`, `ms_key_or_note` (made by `tools/layoutscore.py`) and `ms_franz_lotosblume` hold
  the rules. All but `ms_long_rest` read wrongly before.
