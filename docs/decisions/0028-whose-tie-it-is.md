# 0028 - Where two voices share a note, the curve's side says whose tie it is

- **Date:** 2026-12-31
- **Status:** Accepted

## Context

Two voices on one note print one head with a stem up and a stem down. The reader gave any tie on that
head to both voices, unless only one of them lasted until the tied note. If both did, one was tied that the
page does not tie, with no mark. A second curve on the head was refused, as a head had one tie each way.

## Decision

1. **Above is the upper voice's, below the lower's** (stem up, stem down). MuseScore and LilyPond both draw it so.
2. **A voice that does not last until the tied note still cannot have the tie**, whatever the side. This comes first.
3. **A curve on each side is a tie for each voice.** So a shared head may have two, one a side.
4. **Two heads side by side** (a half and a quarter on one line) are one moment: neither stands in the
   way of the other's tie, and a curve may stop at the nearer one. The other voice's repeats of the note
   do not stand in the way either, if both ends of the tie have this voice's stem.
5. **Compare draws a tie on its voice's side** when a staff has several voices. It used to draw the
   opposite side, so it could not be checked against the print.

## Consequences

- Bars wrong only in a tie on a shared note, and not marked: 191 -> **79**. In 35 of these the tie is only
  given to the other voice: in those looked at, the page draws it under the longer note, which reaches the
  tied one, and the file gives it to the shorter. They are read as printed.
- Unmarked wrong bars, all four collections: 4,314 -> **4,194** (0.63% -> 0.62%). 104 pieces gained notes; 8 lost one or two.
- In two of those 8 the file ties both voices and the page has one curve; it is read as printed. In one
  (lc4946378) a tie into a bar is now dropped, and that bar is marked.
- `ms_shared_ties` must read exactly, each tie in its voice, nothing marked, and be redrawn on the printed side.
- Not touched: a curve between two equal notes drawn as tall as a slur is still read as a slur (0022). Together
  with ties cut by a line's end, it is most of the 680 unmarked bars wrong only in a tie on a note of one voice.
