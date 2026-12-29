# 2026-12-29 - timing, ties, octave lines and false staves

Continues the outside review's open list. All code is in `Reader.cpp` and
`Layout.cpp`. The full before/after run is NOT done yet, so docs/ACCURACY.md
still holds the old figures.

## What changed
- Ties and slurs are told apart by how they are drawn (level, and where the
  ends stand). A tie that cannot be confirmed is marked, no longer dropped silently.
- 8va, 8vb, 15ma lines are read (sign, dashed line, hook), or marked.
- Timing is settled over a whole part at once (`settleTiming`): each column
  begins when a note ends and all end with the bar. Chords and beams over two staves work.
- Dashed lines and runs of ledger lines are never a staff. One such false
  staff spoilt whole pieces: 9 of them held 80% of the wrong bars in the quartets.
- The number of bar 8 or 15 is not an octave clef (it moved the line silently).
- Tremolo strokes are not beams; a triplet's number covers the notes it stands over.

## Numbers so far (strict count, MuseScore 3.6.2)
- 33 Lieder used for tuning: silent errors 2.94% -> 1.81% of bars, wrong bars 560 -> 362.
- Quartets rechecked, chosen because they were the worst (not a fair average):
  Wolf Serenade 4210 -> 21 wrong bars, Haydn 76/1 3923 -> 15, Nielsen 1 7512 -> 98,
  Ravel 424 -> 148, Debussy 625 -> 568.
- Baseline before the changes: Beethoven (ABC) 5.30% silent, OpenScore quartets 13.51%.

## Still open
- Run all collections with the new reader; the Mozart baseline must be redone
  (it failed on chord labels, since fixed in compare.py). Then update ACCURACY.md.
- LilyPond through corpus.py, flagcheck.py, and MuseScore 4 (`ANS_MSCORE`).
- Decision records 0016 (octave lines) and 0017 (timing), cited in the code, are not written.
- Dotted barlines inside a bar (Debussy, 15/8) still split it.
- Note-level confidence, side-by-side proofreading; Dorico, Sibelius, Finale PDFs.
