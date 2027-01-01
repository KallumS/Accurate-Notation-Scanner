# 0038 - Ties moved far from their notes, and ties the file hides or hangs on the wrong voice

- **Date:** 2027-01-01
- **Status:** Accepted. Adds to the count of 0024 and 0036, and to the ties of 0029 and 0032.

## Context

After 0037, 405 bars were wrong only in a tie and not marked, the largest group left.

## Decision

The count (`ties()` in `tools/truth.py`, from the score file alone):

1. **A tie whose every piece is hidden in the score is taken out**, at both ends. Hiding is the mark on the piece (`TieSegment`). The same mark on
   the tie alone hides nothing: MuseScore prints that tie.
2. **Where two voices share a head, a tie that reaches nothing goes to the other voice, if that voice's note lasts until the tied one.**

The reader (`findMovedTies`), for curves no nearer note has claimed:

3. **Two chords that share a tie already can have more.** A left-over curve drawn as a tie, up to 5 spaces from their notes and with an end up to
   3.6 spaces short, is one of theirs. All their ties together then lie in the order of the notes. A curve over the middle of a note is a slur.
4. **If such a curve's height is between a tie's and a slur's, it is read as a tie and marked.**
5. **One curve alone, level, 3 to 5 spaces away,** is a tie if its ends are beside two equal neighbouring notes, not over them, and no
   other note is nearer.

## Evidence

- Rule 3: on 1,569 pieces, left-over flat level curves beyond the old reach, with a tie between the same two chords: 16 ties, no slur.
  A first version also took curves that end over the middle of a note, and turned ten right bars wrong: those are slurs.
- Rule 5: in the same place a slur's end is about a space further in, over the middle of its note. Up to 3 spaces the older rules already decide.
- **Tried and taken out again:** reading a curve between two equal notes as a slur when the voice plays others between them. It mended 41 bars and
  spoiled 327: in broken chords the notes are tied just so, to let them sound on.
- Slurs moved by hand to where a tie would stand stay as they were. Among level curves shaped like slurs, 16 were ties and 6,150 slurs: a mark there would be wrong nearly
  every time.

## Consequences

- Unmarked bars wrong only in a tie: 405 -> 344 by the count, -> **309** by the reader.
- All unmarked wrong bars: 2,458 -> 2,399 by the count, -> **2,359** by the reader; all wrong bars 8,943 -> 8,807 -> **8,764**; notes right 98.85% -> **98.86%**.
- The reader mends 42 bars and spoils 3, all in one song and marked (rule 4). Bars marked though right: 23,273 -> 23,294.
- The 309 left have many small causes: ties at grace notes, at a line's end, moved clean off their notes, or drawn as slurs.
- `ms_far_ties` must read exactly with nothing marked, its slurs over tied chords too.

![Before and after](../far-ties-before-after.png)
