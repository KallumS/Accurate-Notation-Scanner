# 0039 - Notes on the wrong beat, ties cut by a line's end, and parts that count in different times

- **Date:** 2027-01-02
- **Status:** Accepted. Adds to the count of 0024, to the ties of 0029 and to playback (0008).

## Context

After 0038, 309 bars were wrong only in a tie and 234 had notes on the wrong beat, none of them marked.

## Decision

The count (`as_printed()` in `tools/truth.py`, from the score file alone):

1. **A staff that prints one time signature while the score counts another gets the lengths it prints**, its tuplets being hidden. Only if every bar
   under that signature fills the printed time. A printed tuplet number, or one bar that does not fit, leaves them all alone.

The reader:

2. **A dot that no note of its own staff claims belongs to a note of another staff of the same system**, at the same height and just left of it. High above its
   staff or deep below it, a note's dot stands nearer to the next staff.
3. **The two halves of a curve cut by a line's end are judged together** (`findCutTies`). On the same side of the same note, one at the end of a line and one at
   the start of the next, they are a tie even if neither could be told alone. They are then no longer kept as the ends of slurs.
4. **In a bar cut short, groups of three without a number can be triplets.** One staff fills the time signature with them, and the others, set against it, are left
   with holes no rest fills. If at least two voices have such holes and hold the same length, and the groups as triplets last exactly that long, they are triplets. Not in
   6/8 and its like, where three eighths are a beat. The list says what was done; that is a note, not a mark.

Playback:

5. **Parts that count one bar in different times begin and end it together**: the shorter is spread over the longer. Only if every part fills its own time.
   The MusicXML is not touched.

## Evidence

- Rule 1 in its first form went bar by bar. It gave 64 right bars wrong lengths, in three songs whose half notes show that the printed 12/8 is not meant.
- Rule 2: 293 dots went to another staff's note; 222,933 had one on their own. Another 203 dots still belong to no note.
- Rule 3 mended 23 bars and spoiled none when first measured. It was widened after that; the full measurement below includes the wider rule.
- Rule 4: with one holed voice instead of two, it spoiled right bars in Beethoven and two songs: a hole can be a rest that was missed.
- **Tried and not done:** marking every bar where a voice has a hole. Of 2,408 such bars without a mark, 2,340 are right.

## Consequences

- Unmarked bars with notes on the wrong beat: 234 -> 134 by the count, -> **125** by the reader. Wrong only in a tie: 309 -> **299**.
- All unmarked wrong bars: 2,359 -> 2,208 by the count, -> **2,179** by the reader; all wrong bars 8,764 -> 8,378 -> **8,155**; notes right 98.86% -> **98.92%**.
- By the reader, 103 pieces have more notes right and one has one note fewer. Bars marked though right: 23,529 -> 23,503 (23,294 before the count changed).
- In a bar mended by rule 4 the older warning about missing rests stays, though the bar is now right.
- Most of the 125 beats left are single cases. One piece (16 bars) is a fault of the count that stays, because its file has another number of bars than its export.
- **Found, not mended:** the second half of a slur that goes over a line's end can be lost, being first taken for half a tie. Slurs are not in any count.
- `ms_far_dots`, `ms_flat_halves` and `ms_cut_short` must read exactly.

![Before and after](../far-dots-before-after.png)
