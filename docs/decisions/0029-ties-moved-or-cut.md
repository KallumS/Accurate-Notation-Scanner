# 0029 - Ties cut at the last barline, and curves moved by hand

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

Of the unmarked wrong bars, 680 were wrong only in a tie on a note of one voice. Two causes stood out:

- A tie cut by the end of a line stops at the **last barline**. A new key or time printed after that barline
  makes the line longer, so the curve seemed to stop in the middle of it and was dropped.
- Curves an editor has moved. Where their ends stand no longer says tie or slur, and the reader
  went by that more than by their height (0022).

## Decision

1. **The end of a line is its last barline**, unless a note stands after it.
2. **From one note to the next, a curve as flat as a tie is a tie** wherever it was moved to, unless both its
   ends are still over the middles of the notes, where slurs end.
3. **A slur's own distance gives it away.** MuseScore sets slurs exactly 0.9 or 1.1 spaces from the note, ties
   never quite. A tilted curve with one end exactly where a slur's stands is a slur. A level one at that
   distance at both ends and higher than a tie is read as a slur **and marked**: 24 of 30 were slurs.
4. **Tilted and as high as a slur, with no end where slurs have it, is marked** and read as a tie: 20 of 42 were.
5. If a curve could join two different pitches, the pair it is placed for comes before one accepted by rule 2.

## Consequences

- Unmarked bars wrong only in a tie on a note of one voice: 680 -> **522**. All unmarked wrong bars, all four
  collections: 4,194 -> **4,029** (0.62% -> 0.59%). 95 pieces gained notes; 6 lost one to four.
- Two scores that were read exactly now carry a mark on a right bar (rules 3 and 4).
- The distances were measured on these same collections, made with MuseScore 3.6.2. Other versions may set
  slurs elsewhere; then rule 3 says nothing and the older rules decide.
- `ms_cut_ties` must read exactly; in `ms_unsure_curves` just the two curves that cannot be told are marked.
- Not touched: ties between notes spelled differently (G sharp to A flat), half ties at the start of a line whose
  first half was not found, and ties the original's file has but the page does not show.
