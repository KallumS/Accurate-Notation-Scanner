# 0035 - Octave lines between two staves, clefs in a note's place, and notes moved by hand

- **Date:** 2027-01-01
- **Status:** Accepted. Changes one thing in 0016: which staff a line between two staves is for.

## Context

After 0034, 223 bars had a wrong note and no mark. Sorted by how far off the note is, about half were an octave off, 58 were
one step off, and about 25 were off by what a clef change makes.

## Decision

1. **An octave line between two staves that does not show its side** (no hook yet, as it ends on a later line of music, and no
   "va" or "vb") is for the staff under it. Under a single staff and over a piano or its like, that is taken as sure. Between any
   other two staves it is read so, and the bars of both are marked. Before, the nearest staff got it, often the singer's.
2. **A head more than 0.06 of a step off its line or space is marked.** Of 3.36 million heads 99.97% are within 0.01. One that is not
   was moved by hand, and the file often means the note beside it. Small notes keep the old limit of 0.3.
3. **A clef printed in the same place as a note comes after that note**, and the bar is marked. Engravers tuck a clef over a low note.
4. **A clef on a line where no such clef stands** (an F clef on the bottom line) is a second one, for a low voice under the staff.
   The staff keeps its own, and the bars are marked. It is not written out.
5. **An octave line under two voices** is followed for both and marked: it is often for the low voice alone.
6. **When a sign's line could not be followed**, a dashed line that begins the next line of music by that staff is marked too.

## Evidence

- Rule 1: in the collections, every line between two staves whose hook is printed (647) points down, to the lower staff. Of the 227
  without a hook the file gives 215 to the lower staff, none to the upper, and has no line at all for 12.
- Rule 2: of the full-size heads off by 0.06 to 0.3, 88 stood in bars that were wrong and unmarked, 84 in right ones.
- Rule 3: all seven bars with a full-size note less than 0.3 of a space right of the clef's edge, read by the new clef, were wrong.
- Rule 5: 11 bars wrong and unmarked against 14 right. Over two voices it is 16 against 142, so lines above are not marked for it.

## Consequences

- Unmarked bars with a wrong note: 223 -> **64**. On the same 1,609 pieces, all unmarked wrong bars 3,301 -> **3,120**, all wrong bars
  10,174 -> **9,822**, notes right 98.68% -> **98.79%**. 58 pieces better in notes, one worse, by one note.
- No bar that was right became wrong. Needless marks did not grow.
- Rule 4 mends a real fault: an F clef on line 0, -1 or -3 went into the MusicXML, and music21 refused the whole file.
  Three songs by Lili Boulanger that could not be compared now can, which makes 1,612 pieces.
- Of the 64 left, those looked at are mostly things the page does not show: notes of one hand on the other's staff that the line over that staff does not
  move in the file, and clefs the file counts from another note. They stay counted as wrong.
- `ms_octave_between` must read exactly with nothing marked; `ms_unsure_places` must have its three places marked.

![Before and after](../octave-lines-before-after.png)
