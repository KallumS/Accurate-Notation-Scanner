# 0036 - New keys, signs that are two in one, and sharps and flats the engraver's file lost

- **Date:** 2027-01-01
- **Status:** Accepted. Adds to the count of 0024 and 0033.

## Context

After 0035, 617 bars had a wrong sharp or flat and no mark, the largest group left.

## Decision

The count:

1. **`tools/truth.py` gives back sharps and flats that MuseScore's export lost**, from the score file's own pitches, and only where a voice
   has the same letters and octaves, chord by chord. Transposing parts are left alone. What the reader read is never used.
2. **A natural and a sharp in one sign is a sharp** in `tools/compare.py`; music21 makes it a natural.

The reader:

3. **That sign (and a natural with a flat) is read.** It was left out, and nothing said so.
4. **Naturals may come after a new key's signs**, when they are exactly the signs of the old key that are gone.
5. **A new key may stand before the barline of a repeat**, after the last note of the bar before. It belongs to the next bar.
6. **Inside a line of music, one or two signs on one staff alone are not a new key.** A real one is printed on every staff at the same place.
   They belong to the chord after them. Where several staves do agree, the whole packed group is the key, also the part of it that stands close to a note.
7. **A note beamed across to the other staff, without a sign, is marked** when that staff altered the same note earlier in the bar. Engravers differ on
   which staff's sign it keeps.
8. Compare draws a key that stands before a repeat's barline there, and not over the first note.

## Evidence

- Rule 1: 555 notes in five pieces; two quartets, a first violin each, made up 336 of the 617 bars. 124 pieces have no score file here and could not be checked.
- Rule 6: in 62 pieces the reader's key was not the file's somewhere, often on one staff only; after it, in 36.
- Rule 7: of 22 such bars the reader had 7 wrong and unmarked and 11 right. The other patterns tried were right ten times or more for each time they were wrong,
  and are not marked.

## Consequences

- Unmarked bars with a wrong sharp or flat: 617 -> 282 by the count, -> **139** by the reader. All unmarked wrong bars: 3,129 -> 2,978 by the count,
  -> **2,845** by the reader; all wrong bars 9,701 -> **9,433**; notes right 98.80% -> **98.82%**. 115 pieces better in notes, one worse, by two notes.
- Three bars that were right are wrong now, in two songs, two of them marked. 13 wrong bars lost a mark that was about something else.
- Of the 139 left, those looked at are mostly single cases: a sharp the file has and the page does not print, notes tied from a grace note, and piano chords
  across two staves. Notes beamed across after a sign on their own staff are 15 bars of it: marking them would mark 156 right ones.
- `ms_new_keys` must read exactly with nothing marked; `ms_unsure_sign` must read exactly with bar 1 marked.

![Before and after](../new-keys-before-after.png)
