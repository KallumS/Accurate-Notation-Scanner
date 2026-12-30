# 0023 - Whose a rest is, and how long, is told by the voices around it

- **Date:** 2026-12-30
- **Status:** Accepted

## Context

About 1,400 song bars were counted wrong only in their rests, with no mark. In the 607 songs
studied they were 641 bars. Two thirds were not misreadings but faults of the files the reader
is measured against (0024). The others were, and had four causes.

## Decision

1. **A rest hanging between the two staves of a piano** went to the nearer staff. It goes to the
   other one when both staves then add up, voice by voice, and did not before
   (`restsBetweenStaves`). Otherwise it stays where it is drawn.
2. **A rest that fills its bar is as long as the bar**, also in a pickup, a bar cut in two by a
   repeat, and the last bar that completes a pickup; so are the rests of staves not printed in
   that line. They used to be given the whole time signature.
3. **A bar is taken for half a bar only where something cuts it**: a repeat, a double bar, an
   ending, or the end of a line. Two halves on either side of an ordinary barline are two bars read
   short, and are marked.
4. **Two time signatures side by side** (12/8 C, for a singer in C over a piano in 12/8): a part
   has the one its voices add up to, and is checked against that. If they do not say, the bar is
   marked. Where every staff prints both, the bars change from one to the other (6/8 9/8): then this
   rule is not used, and the bars that do not fit are marked. A part that prints no signature where the others change follows the others.
5. **A rest straight under a note of a triplet** is the other voice's, as a note there would be, when
   the triplet is complete without it.

## Consequences

- All four collections, counted as in 0024: unmarked wrong bars 4,885 -> 4,532 (0.72% -> 0.67%),
  songs 1.47% -> 1.33%. 103 pieces changed: 80 have fewer unmarked bars, 9 have more, by 1 to 4 bars.
- In the songs studied, bars wrong only in rests and not marked: 216 -> 45. In the 634 songs kept
  aside, all unmarked bars: 1,134 -> 1,002.
- Left alone, because the page does not say: a whole rest halfway between two staves where neither
  staff needs it, and how a hidden staff's rest is divided in the original.
- A first bar whose notes are read too short (triplets that carry no 3) is still taken for a
  pickup, and now its rests are short too. That happened in three songs.
- `ms_rests` and `ms_two_times` (`tools/layoutscore.py`) must read exactly.

![Before and after](../rests-before-after.png)
