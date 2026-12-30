# 0022 - How high a curve arches tells a tie from a slur when its ends do not

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

After 0021, ties were the largest group of mistakes with no mark in ordinary songs. Ties and
slurs between two equal notes were told apart by where their ends stand. That fails where
somebody has moved the curve, where it stops short of an accidental, and at the end of a line.

33,000 pairs of notes and curves from the 607 songs studied in 0021 were compared with the
engraver's own file. Engravers draw a tie flatter than a slur of the same width: 5 spaces wide,
0.9 high against 1.4; from 9 spaces on a tie stays at 1.4 while a slur goes on growing. From a
width of 2 spaces up hardly anything stands between the two.

## Decision

1. **Where the ends leave it open, the height decides** (`drawnAs`). Where the ends say tie or
   slur they are still believed.
2. **A flat curve is looked for further from its notes** (1.75 spaces instead of 1.3 above or
   below, 2.1 instead of 1.3 beside), but only when no note is nearer.
3. **At the end of a line** a curve as high as a slur is not half a tie.
4. **A curve placed as a tie but exactly as high as a slur, or the reverse, is marked.** In the
   songs these were ties about as often as slurs, so the page does not say (0002). This is
   for curves whose two ends are level, on neighbouring notes.
5. **One grace note among several can be tied to its note** when the curve begins beside it and
   is as thick as a tie. Thinner ones are the slurs of a run of grace notes.

## Consequences

- Wrong bars with no mark, all four collections run whole: 8,105 -> 7,018 (1.19% -> 1.03%);
  songs 2.64% -> 2.33%, quartets 0.40% -> 0.34%, Mozart 0.68% -> 0.62%, Beethoven 0.30% ->
  0.15%. 438 pieces better, 79 worse. Right bars marked needlessly: no change of note.
- In the 607 songs studied, bars wrong only in a tie and not marked: 572 -> 311.
- The 634 songs left alone: 2.28% -> 1.89% unmarked. They were run again after two late
  changes (rule 4, and the "only when" of rule 2), which came from the small sets and the
  made scores, not from those songs; the figure did not move.
- Notes right went from 96.46% to 96.55%, but about half of the songs' gain is the comparison
  losing its place less often in five songs that repeat themselves (+1,503 and -158 notes for a
  handful of ties). Without those five, unmarked bars in the songs still fall by 12%.
- What is left is mostly not in the curve. Where two voices share one printed head, the original
  file often gives the tie to the voice that has already ended; the page cannot show that, and
  the longer note is read as tied. The count was not changed to excuse it.
- The heights are MuseScore's. LilyPond's ties are flatter than its slurs too, and none of its
  test pieces got worse, but they were not measured curve by curve.
- `ms_moved_curves` must read exactly; `ms_either_curve` must be marked in its first three bars.
  Before, both "passed every check" and were wrong. Both are made by `tools/layoutscore.py`.

![Before and after](../ties-before-after.png)
