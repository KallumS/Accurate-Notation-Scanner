# 0032 - Ties in chords, past other voices, at grace notes and far from their notes

- **Date:** 2027-01-01
- **Status:** Accepted

## Context

After 0031, 543 bars were wrong only in a tie and had no mark. They were sorted by cause, and the curves behind them
measured against the engraver's own files. No single cause was large; seven could be told apart, and six could be helped.

## Decision

1. **Ties between the same two chords lie in the order of their notes.** When a curve is left over because its note
   already has another's, that other one moves to the neighbour it also fits.
2. **A whole note may be tied past a note with a stem on the same line.** A whole note has no stem to show its voice,
   but one with a stem between two whole notes belongs to another voice.
3. **Ties at grace notes go by height and distance** (553 curves measured). A tie may also lead from a note to the grace
   note right after it, and come out of a group of grace notes if it begins beside the last. MuseScore sets slurs
   exactly 0.9 spaces from the note; such a curve is a slur.
4. **A curve belongs to the line of music whose notes stand at its ends**, not to the nearest staff: over very high notes
   the nearest staff is the line above.
5. **A curve as flat as a tie may stand up to 3 spaces from its notes**, not 1.75.
6. **Two doubtful shapes are marked.** A curve as high as a slur but not set where slurs are stays a slur. One cut by a
   line's end that begins right beside its note is read as a tie.
7. **A grace note counts as the other end of a tie**, so that tie is no longer marked as having one end. Out of a group
   of grace notes the mark stays: there a short slur can look the same.

## Consequences

- All unmarked wrong bars: 3,631 -> **3,492** (0.53% -> 0.51%). 116 pieces better, 12 worse, each by a few
  notes; one song (lc6766045), whose bars do not line up, has six more unmarked bars after rule 7.
- Unmarked bars wrong only in a tie: 543 -> **395**.
- Notes right stay at 98.49% (songs 97.57% -> 97.58%): a tie read wrong seldom costs the note.
- Rule 7 removed 75 marks in the pieces compared; 8 of them stood on a bar that is wrong for another reason.
- A limit on rule 5 (only between neighbouring notes) was tried and dropped: it mended 4 bars and spoiled 10.
- `ms_chord_ties` must read exactly; the reader before had ties wrong in seven of its eight bars.
- Not solved: ties the file gives one end only (the page shows a whole tie), ties to a note hidden on the page, high
  curves that stand exactly where a slur would, and ties across staves.
- Curves moved by hand were measured in MuseScore 3 only.
