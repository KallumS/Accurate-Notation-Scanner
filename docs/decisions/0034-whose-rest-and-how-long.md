# 0034 - Rests in the middle between two staves, in short bars, and of staves not shown

- **Date:** 2027-01-01
- **Status:** Accepted

## Context

After 0033, 284 bars were wrong only in their rests and had no mark. 0023 had settled the commonest causes. The rest were
sorted by what differs, and about 60 looked at on the page.

## Decision

1. **A rest near the middle of the gap between two staves of a piano** goes to the other staff when its own adds up only
   without it and the other does not add up as it is. "Near the middle" is 0.35 to 0.65 of the way.
2. **A bar shorter than its time signature, for no reason the page gives,** stays marked where it has notes. A staff that only
   rests there rests as long as the notes last, if two staves agree on that or the resting ones are not shown, and if the
   length is a whole number of eighths.
3. **Staves not shown during a rest of several bars** rest in every one of them. They were empty, and the later bars were marked.
4. **One rest or note that alone lasts as long as a triplet or longer is not in it**, though the bracket stands over both.
5. **A bracketed number between two staves** is the further staff's when only that one has as many equal notes as it says.

## Alternatives

- Rule 1 for every rest in the gap: it spoiled about as many bars as it mended. Nearly all of those rests stood close to one staff,
  nearly all the right ones near the middle, so the limit is set there.
- Rule 2 from one staff alone, with the others shown: wrong in quartets, where that one staff had been read short.
- Changing the count, so that a rest the file keeps on the other staff is right: not done. The count says what the file says.

## Consequences

- All wrong bars, marked or not: 10,375 -> **10,174**; unmarked 3,379 -> **3,301** (0.50% -> 0.48%). 60 pieces better in notes,
  6 worse by 1 to 15 notes.
- Bars wrong only in rests and unmarked: 284 -> **213**. Most of these are not misreadings:
  58 rests that the file counts to one staff of the piano and prints on the other (116 bars in the count; where looked at, the page shows what was read);
  33 of a silence the file divides otherwise, chiefly in staves not shown; 42 whole-bar rests of another length, most in
  bars whose real length the page does not tell.
- One bar is newly wrong without a mark (lc6259106, bar 23: the file leaves a hole after a dotted half note).
- `ms_whose_rests` must read exactly, and only its short bar may be marked.

![Before and after](../whose-rests-before-after.png)
