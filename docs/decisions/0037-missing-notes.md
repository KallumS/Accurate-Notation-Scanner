# 0037 - Notes the file hides, notes near the next line of music, and whose a line is

- **Date:** 2027-01-01
- **Status:** Accepted. Adds to the count of 0024, 0033 and 0036.

## Context

After 0036, 565 bars had a note missing and no mark, the largest group left.

## Decision

The count:

1. **A note the file says is not printed (`print-object="no"`) is left out** by `tools/compare.py`, as such rests are. These are mostly turns,
   trills and harmonics written out for playing.
2. **But it counts when it has a printed stem and another voice prints the same note at the same place**: one head with a stem for each voice.
   This is decided from the file alone. What the reader read is never used.

The reader:

3. **A very low or very high note between two lines of music goes to the staff its ledger lines belong to.** Until now it went to the nearer
   one. Distance decides only when the ledger lines do not.
4. **When a line of music hides some parts, its staves have no names, and a staff fits several parts equally well, every bar of that line is
   marked, for every part it could be.** Until now only the first bar was. Which part is chosen has not changed.
5. **The same when a second unnamed part first appears** beside one just like it: the bars before it are marked for both.
6. **One mark can name several bars** (`Issue::lastMeasure`, `lastBar` in the report). `tools/marks.py` counts it on each of them, and the app
   says "Bars 5-6".
7. **Nothing in the font Campania is music.** MuseScore prints harmony analysis with it (I, V7/ii), and its flats and sharps have the codes that music
   fonts give to noteheads. They were read as small notes.

## Evidence

- Rule 2: leaving out every hidden note made about 200 bars count as having a note too many, where the page shows a head with two stems. Hidden notes
  beamed with printed ones stood in bars read right 291 times of 304; hidden notes with no stem, at a printed note's place, 6 times of 168.
- Rule 4: 23 lines of music in nine pieces, 98 bars. The part with the notes was the first that fits in 64 bars, the last in 31, and several in 3. Six of
  the nine pieces are too few to choose a better guess by, so it is marked.

## Consequences

- Unmarked bars with a note missing: 565 -> 217 by the count, -> **109** by the reader. With a note too many: 94 -> **26**, the other half of the same faults.
- All unmarked wrong bars: 2,845 -> 2,591 by the count, -> **2,458** by the reader; all wrong bars 9,068 -> **8,943**; notes right 98.84% -> **98.85%**.
- 121 bars mended and none spoiled. 141 more wrong bars are marked, and no mark on a wrong bar was lost. Bars marked though right: 23,422 -> 23,196:
  rule 4 adds about 200, rule 7 takes away about 430.
- Of the 109 left, about half are still notes the file hides: their stems are hidden too, or are not where the file suggests. About 25 are one head for two
  voices of different lengths, and about ten are small notes.
- `ms_near_next_line` must read exactly with nothing marked; `ms_whose_line` must be marked in bars 1-2 and 5-6, for both voices, and nowhere else.

![Before and after](../missing-notes-before-after.png)
