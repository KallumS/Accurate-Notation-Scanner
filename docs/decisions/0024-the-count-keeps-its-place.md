# 0024 - The count keeps its place, and the engraver's file is checked against the score

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

The figures in ACCURACY.md rest on `tools/compare.py` and on the MusicXML that MuseScore writes
beside each PDF. Both had faults, found while ties (0022) and rests (0023) were studied:

- Bars were lined up staff by staff with a general text-comparing routine. In music that
  repeats it lost its place: a handful of changed ties moved one song by 623 notes.
- music21 stretches a whole-bar rest to the time signature, whatever length the file gives.
- MuseScore exports a rest that was moved to the piano's other staff on its old staff, though it
  draws it on the new one and the score says so.
- Where staves count in different times at once, it gives rests a stretched length.

## Decision

1. **Bars are lined up for all parts together**, in the order that leaves the fewest notes
   missing or extra (`line_up`).
2. **Whole-bar rests keep the length written in the file.**
3. **`tools/truth.py` corrects the export's rests from the composer's own score**, never from what the
   reader read. Notes are not touched. A voice whose notes and rests do not match one by one between
   the two files is left as it is, and so is a piece whose bars are not the same in number. `tools/bigcorpus.py` does this by itself and keeps the export
   (`*.exported.musicxml`).
4. **Old and new versions are counted again the same way**, and figures from before are not set beside
   figures from after.

## Alternatives

- Counting a rest on either staff as right: simpler, but it would also excuse real mistakes.
- Leaving rests out of the count: it would hide the faults of 0023.

## Consequences

- 1,443 rests moved and 835 given their written length in 191 songs; 15 rests in four other
  pieces. In six pieces the export has fewer bars than the score, so they are left as exported.
  In all the others every voice matched the score one to one.
- The same reader (that of 0022), old count and new: notes right 96.55% -> 96.71%, unmarked wrong
  bars 7,018 -> 4,885 (1.03% -> 0.72%). For the reader before all this work (636a15b): 91.11% ->
  91.55%, 10.46% -> 7.34%. Its progress is therefore a little smaller than was said before.
- *Hymne à Vénus* (Holmès), counted 758 notes too low before, now stands at 2,804 of 3,090.
- `Tests/test_compare.py` checks the lining-up and the corrections on bars worked out by hand.
- The figures of November, and those for LilyPond, are from the old count.
